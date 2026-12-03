#include <iostream>
#include <fstream>
#include <sstream>
#include <fstream>
#include <string>
#include <locale>
#include <vector>
#include <exception>
#include <pwd.h>
#include <dirent.h>

// サンプリングレート変換に libsamplerateを使用するのでlibsamplerate-devをインストールすること
// sudo apt-get install libsamplerate-dev
// Ubuntu 22.04でlibsamplerateをインストールすると以下にヘッダとライブラリが入る
// /usr/include/samplerate.h
// /usr/lib/x86_64-linux-gnu/libsamplerate.a
// /usr/lib/x86_64-linux-gnu/libsamplerate.so
// libsamplerateの使い方は
// http://www.mega-nerd.com/SRC/index.html
#include <samplerate.h>

// httplib
// cpp-httplibを使用
// https://github.com/yhirose/cpp-httplib
#include "httplib.h"

// json
// C++のjsonライブラリnlohmann-jsonを使用
// https://github.com/nlohmann/json
#include "nlohmann/json.hpp"

// TTS 
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <stdarg.h>

// ReadSpeakerから提供されているAPIを利用
// /usr/vtにインストールされているとすると
// /usr/vt/libttsにあるlibttsapi.hとlibttsapi_ext.hをインクルード
// /usr/vt/libapi/x64にあるライブラリをリンクする
#include "libttsapi.h"
#include "libttsapi_ext.h"

enum TTSError { NO_ERR = 0, JSON_READ_ERR = 1, TTS_ERR = 2, HTTP_ERR = 3 };
  
using json = nlohmann::json;

using namespace httplib;

using namespace std::chrono_literals;

// for TTS
// generated TTS sound is stored in vecPCM
std::vector<char> vecPCM;
std::vector<char> vecPCM_ErrVoice;
int PlaySamplingRate;
bool TTSandPostResponseFlag = false;
std::string TTSID;
std::string ServerHost;
std::string SpeakerName;
int ServerPort;
bool NoWaveHeaderFlag = false;
std::string VoiceFileDir;

bool ReadAudioData(const std::string& filename, std::string& data);
int ReadText(char* szFileName, char** pBuffer);
int WritePCM(const char* szFileName, int nBufSize, char* pBuffer, const char *szMode);
void GenerateCurrentTimeString(std::string& timestring);
void GenerateCurrentTimeString2(std::string& timestring);
int TTSText(const char *ptext, float volume, float rate, float pitch, bool isSSMLText, bool FileSaveFlag);
void SamplingRateConvert(char *srcData, int srcSize, std::vector<char> &dstData, int &dstSize);
int TTSCall(std::string& command);

// for httplib
void HandlePost(const httplib::Request& req, httplib::Response& res);
std::string HttpServerHost;

void MemoryInit();
int LoadConfig();

// 変数初期化
void MemoryInit()
{
  vecPCM.clear();
  vecPCM_ErrVoice.clear();
  TTSandPostResponseFlag = false;
  TTSID.clear();
}

bool ReadAudioData(const std::string& filename, std::string& data)
{
  std::ifstream file(filename, std::ios::binary);
  if(!file){
    std::cerr << "Failed to open audio file" << std::endl;
    return false;
  }
  // ファイルからデータを読み取る
  data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
  return true;
}

int ReadText(char* szFileName, char** pBuffer)
{
  FILE* file;
  int nFileSize = 0;
  file = fopen(szFileName, "rb");
  if(file == NULL){
    return -1;
  }
  fseek(file, 0, SEEK_END);
  nFileSize = ftell(file);
  fseek(file, 0, SEEK_SET);
  *pBuffer = (char*)malloc(nFileSize);
  memset(*pBuffer, 0x00, nFileSize);
  fread(*pBuffer, nFileSize, 1, file);
  fclose(file);

  return nFileSize;
}

int WritePCM(const char* szFileName, int nBufSize, char* pBuffer, const char *szMode)
{
  FILE* file;

  file = fopen(szFileName, szMode);

  if(file == NULL){
    return -1;
  }
  fwrite(pBuffer, nBufSize, 1, file);
  if(file != NULL)
    fclose(file);

  return 0;
}

int TTSText(const char *ptext, float volume, float rate, float pitch, bool isSSMLText, bool FileSaveFlag)
{
  int bFirst = 1;
  int bAll = 1;
  int nRet = TTS_RESULT_CONTINUE;
  int nVoiceLen = 0;
  int nVol = (int)(volume * 100);
  int nRate = (int)(rate * 100.0);
  int nPitch = (int)(pitch * 100.0);
  
  SOCKET sockfd = INVALID_SOCKET;

  char *szServerIP = (char *)ServerHost.c_str();
  int nPort = ServerPort;
  char *szSpeaker = (char *)SpeakerName.c_str();

  TTSSYNC TTSSync = {0,0,0};

  std::string textdata(ptext);
  char *szText = (char *)textdata.c_str();
  int nLen = strlen(szText);
  char *pVoiceData = NULL;

  int retVal = NO_ERR;
  
  int Text_Format = TEXT_UTF8;
  if(isSSMLText) Text_Format = TEXT_SSML;
  pVoiceData = _TTSRequestBufferSync(&sockfd, szServerIP, nPort, szText, nLen, &nVoiceLen, szSpeaker, FORMAT_DEFAULT, Text_Format, nVol, nRate, nPitch, 1, bFirst, bAll, &nRet, &TTSSync, NULL);
  if(nRet == TTS_RESULT_SUCCESS){
    fprintf(stderr, "TTSRequestBufferSync Success\n");
    fprintf(stderr, "Utterance: %s\n", textdata.c_str());
    fprintf(stderr, "Voice Length %d\n", nVoiceLen);

    // 出力結果には、WAVEフォーマット用のヘッダが入っている
    // nVoiceLenはヘッダすべてを含んだデータサイズ
    // そのうち、ヘッダ部分のサイズは58バイト
    // 50バイト目から'data'の文字が、54バイト目からPCMデータのサイズが入っている
    // PCMデータサイズとnVoiceLen-58が一致するか確認して、一致しなかったらヘッダが想定と違うということでエラーとする
    int HeaderSize = 58;
    int size = ((pVoiceData[57]<<24)&0xff000000) | ((pVoiceData[56]<<16)&0xff0000) | ((pVoiceData[55]<<8)&0xff00) | (pVoiceData[54]&0xff);
    if(size != nVoiceLen-58){
      fprintf(stderr, "Output Header Size is something wrong!\n");
      fprintf(stderr, "Header is assumed to be 58, but output header is %d\n", nVoiceLen-size);
      retVal = TTS_ERR;
    }

    vecPCM.clear();
    if(PlaySamplingRate == 16000){
      // 16kHzに変換したデータを使うなら
      char *srcData = (char *)(&(pVoiceData[HeaderSize]));
      int srcSize = nVoiceLen - HeaderSize;
      std::vector<char> dstData;
      int dstSize;
      SamplingRateConvert(srcData, srcSize, dstData, dstSize);
      fprintf(stderr, "Original Data Size:%d, Converted Data Size:%d\n", srcSize, dstSize);
      // ヘッダを書き換える
      int filesize = dstSize + HeaderSize - 8;
      // ファイルサイズ（先頭の２バイト以降のサイズ）
      pVoiceData[4] = ((filesize - 8) >> 0)  & 0xff;
      pVoiceData[5] = ((filesize - 8) >> 8)  & 0xff;
      pVoiceData[6] = ((filesize - 8) >> 16) & 0xff;
      pVoiceData[7] = ((filesize - 8) >> 24) & 0xff;
      // サンプリングレート
      pVoiceData[24] = (PlaySamplingRate >> 0)  & 0xff;
      pVoiceData[25] = (PlaySamplingRate >> 8)  & 0xff;
      pVoiceData[26] = (PlaySamplingRate >> 16) & 0xff;
      pVoiceData[27] = (PlaySamplingRate >> 24) & 0xff;
      // バイト／秒
      pVoiceData[28] = ((PlaySamplingRate * (16 / 8)) >> 0)  & 0xff;
      pVoiceData[29] = ((PlaySamplingRate * (16 / 8)) >> 8)  & 0xff;
      pVoiceData[30] = ((PlaySamplingRate * (16 / 8)) >> 16) & 0xff;
      pVoiceData[31] = ((PlaySamplingRate * (16 / 8)) >> 24) & 0xff;
      // 他は生成時のヘッダと同じ情報
      if(!NoWaveHeaderFlag){
	// ヘッダ部分をコピー
        vecPCM.insert(vecPCM.end(), pVoiceData, pVoiceData+HeaderSize);
      }
      char *pVoiceData16 = dstData.data();
      // 音声データをコピー
      vecPCM.insert(vecPCM.end(), pVoiceData16, pVoiceData16+dstSize);
      if(NoWaveHeaderFlag){
        nVoiceLen = dstSize;
      }else{
        nVoiceLen = dstSize + HeaderSize;	
      }
    }else{  
      // オリジナルの22.05kHzのデータを使うなら
      if(NoWaveHeaderFlag){
	// 音声データをコピー
        vecPCM.insert(vecPCM.end(), pVoiceData+HeaderSize, pVoiceData+nVoiceLen);
      }else{
	// ヘッダ部分と音声データをコピー
        vecPCM.insert(vecPCM.end(), pVoiceData, pVoiceData+nVoiceLen);
      }
    }
    if(FileSaveFlag){
      // ファイルに出力する場合の例
      std::string filename = TTSID + ".wav";
      std::string output_mode = "ab";
      WritePCM(filename.c_str(), nVoiceLen, (char *)(&(vecPCM[0])), output_mode.c_str());
    }
  }else{
    fprintf(stderr, "Utterance: %s\n", textdata.c_str());
    fprintf(stderr, "TTSRequestBufferSync failed %d\n", nRet);
    std::string timestring;
    GenerateCurrentTimeString(timestring);
    FILE *fp;
    fp = fopen("TTSServer_ErrorLog.txt", "a");
    fprintf(fp, "%s: TTSRequestBufferSync failed %d\n", timestring.c_str(), nRet);
    fclose(fp);
    retVal = TTS_ERR;
  }
  if(TTSSync.pPhoneme){
    free(TTSSync.pPhoneme);
    TTSSync.pPhoneme = NULL;
  }
  if(pVoiceData){
    free(pVoiceData);
    pVoiceData = NULL;
  }
  return retVal;
}

void GenerateCurrentTimeString(std::string& timestring)
{
  time_t currenttime;
  struct tm *timetext;

  time(&currenttime);
  timetext = localtime(&currenttime);
  char timeid[128];
  sprintf(timeid, "%04d%02d%02d%02d%02d%02d", 
          1900+timetext->tm_year,
          timetext->tm_mon+1,
          timetext->tm_mday,
          timetext->tm_hour,
          timetext->tm_min,
          timetext->tm_sec);
  timestring = timeid;
}

void GenerateCurrentTimeString2(std::string& timestring)
{
  time_t currenttime;
  struct tm *timetext;

  time(&currenttime);
  timetext = localtime(&currenttime);
  char timeid[128];
  sprintf(timeid, "%04d/%02d/%02d %02d:%02d:%02d", 
          1900+timetext->tm_year,
          timetext->tm_mon+1,
          timetext->tm_mday,
          timetext->tm_hour,
          timetext->tm_min,
          timetext->tm_sec);
  timestring = timeid;
}

// example
//{
//  "text_ssml": "<speak>今日はとても<emphasis level=\\\"strong\\\">寒かった</emphasis>です。</speak>",
//  "text": "おはようございます。",
//  "tts_volume": 1.3,
//  "tts_rate": 1.0,
//  "tts_pitch": 1.2
//}
// text_ssmlとtextが両方含まれていたら、text_ssmlを優先する
// どちらも含まれていなかったらエラーを返す
int TTSCall(std::string& command)
{
  json j = json::parse(command);

  int retVal = NO_ERR;
  
  // "textと"text_ssml"のキーは優先的に処理する
  bool isUtteranceKey = !j["text"].empty();
  bool isUtteranceSSMLKey = !j["text_ssml"].empty();

  // Volume 0-500
  float volume = 1.0;
  if(!(j["tts_volume"].empty())){
    volume = j["tts_volume"];
    if(volume < 0.0) volume = 0.0;
    else if(volume > 5.0) volume = 5.0;
  }

  // Rate 50-400
  float rate = 1.0;
  if(!(j["tts_rate"].empty())){
    rate = j["tts_rate"];
    if(rate < 0.5) rate = 0.5;
    else if(rate > 4.0) rate = 4.0;
  }

  // Pitch 50-200
  float pitch = 1.0;
  if(!(j["tts_pitch"].empty())){
    pitch = j["tts_pitch"];
    if(pitch < 0.5) pitch = 0.5;
    else if(pitch > 2.0) pitch = 2.0;
  }

  bool FileSaveFlag = false;
  if(!(j["FileSave"].empty())){
    FileSaveFlag = j["FileSave"];
  }

  NoWaveHeaderFlag = false;
  if(!(j["NoWaveHeader"].empty())){
    NoWaveHeaderFlag = j["NoWaveHeader"];
  }

  bool isSSMLText = false;
  
  if(isUtteranceSSMLKey){
    std::string ssml_text = j["text_ssml"];
    isSSMLText = true;
    if(!TTSandPostResponseFlag){
      GenerateCurrentTimeString(TTSID);
      TTSandPostResponseFlag = true;
      retVal = TTSText(ssml_text.c_str(), volume, rate, pitch, isSSMLText, FileSaveFlag);
      TTSandPostResponseFlag = false;
    }
  }else if(isUtteranceKey){
    std::string text = j["text"];
    if(!TTSandPostResponseFlag){
      GenerateCurrentTimeString(TTSID);
      TTSandPostResponseFlag = true;
      retVal = TTSText(text.c_str(), volume, rate, pitch, isSSMLText, FileSaveFlag);
      TTSandPostResponseFlag = false;
    }
  }else{
    retVal = JSON_READ_ERR;
  }
  return retVal;
}

// POSTリクエストを処理するハンドラ
void HandlePost(const httplib::Request& req, httplib::Response& res)
{
  std::cerr << "post request received" << std::endl;
  auto val = req.body;

  int TTSerror = TTSCall(val);
  std::string timestring;
  GenerateCurrentTimeString2(timestring);

  if(TTSerror == NO_ERR){    
    res.status = 200;
    res.set_content_provider(
      vecPCM.size(),
      "audio/wave", 
      [](size_t offset, size_t length, httplib::DataSink& sink){
        sink.write(&vecPCM[offset], length);
        return true;
      }
    );
    res.set_header("Content-Type", "audio/wave");
    fprintf(stderr, "Audio data [size %d] was sent\n", (int)vecPCM.size());
    fprintf(stderr, "[%s] http request status : %d\n", timestring.c_str(), res.status);
  }else{
    if(TTSerror == TTS_ERR){
      res.status = 501; // HOYA Synthesize Error
    }else{
      res.status = 500; // Internal Server Error
    }
    std::string VoiceFile = VoiceFileDir + std::string("/please_implement_tts_server.wav");
    std::string ErrorVoice;
    if(!ReadAudioData(VoiceFile, ErrorVoice)){
      res.status = 502; // No Error Voice
      res.set_content("Failed to synthesize voice", "text/plain");
      fprintf(stderr, "Failed to synthesize voice (no audio data was sent)\n");
      fprintf(stderr, "[%s] http request status : %d\n", timestring.c_str(), res.status);
    }else{
      // エラーメッセージを発話するためのファイルは、ヘッダサイズ44バイトの
      // リニアPCM（16bit、モノラル）のWavファイルを仮定
      int HeaderSize = 44;
      int DataOffset = 0;
      char* pVoice = (char *)ErrorVoice.c_str();
      int VoiceDataSize = ErrorVoice.size();
      if(NoWaveHeaderFlag){
	DataOffset = HeaderSize;
      }
      vecPCM_ErrVoice.clear();
      vecPCM_ErrVoice.insert(vecPCM_ErrVoice.end(), pVoice+DataOffset, pVoice+VoiceDataSize);
      res.set_content_provider(
        vecPCM_ErrVoice.size(),
        "audio/wave", 
        [](size_t offset, size_t length, httplib::DataSink& sink){
          sink.write(&vecPCM_ErrVoice[offset], length);
          return true;
        }
      );
      res.set_header("Content-Type", "audio/wave");
      fprintf(stderr, "Failed to synthesize voice (error voice was sent)\n");
      fprintf(stderr, "[%s] http request status : %d\n", timestring.c_str(), res.status);
    }
  }
}

int main(int argc, char * argv[])
{
  if(LoadConfig() < 0){
    std::cerr << "Config file load error" << std::endl;
  }
  MemoryInit();

  Server svr;

  std::cerr << "start tts http server" << std::endl;
  svr.Post("/synthesize", HandlePost);
  svr.listen(HttpServerHost.c_str(), 15000);
  
  return 0;
}

// convert sampling rate
// 16bit, 1channel, shortデータ, 22050Hz -> 16000Hzの変換限定
void SamplingRateConvert(char *srcData, int srcSize, std::vector<char> &dstData, int &dstSize)
{
  int srcFrame = srcSize / 2;
  const short *psData = (const short *)srcData;
  float *pfData = new float[srcFrame];
  // convert short to float
  src_short_to_float_array(psData, pfData, srcFrame);

  // convert 22.05kHz -> 16kHz
  float *pfConvertedData = new float[srcFrame];
  SRC_DATA VoiceData;
  VoiceData.data_in = pfData;
  VoiceData.data_out = pfConvertedData;
  VoiceData.input_frames = srcFrame;    // The number of frames of data pointed to by data_in
  VoiceData.output_frames = srcFrame;   // Maximum number of frames pointer to by data_out
  VoiceData.src_ratio = 16000.0 / 22050.0;
  // SRC_SINC_BEST_QUALITY - これは数学的なsinc関数から派生した帯域制限された補間器であり、
  //   最高品質の sinc ベースのコンバータであり、97% の帯域幅で 97 デシベル (dB) の最悪の信号対雑音比 (SNR) を提供します。
  // SRC_SINC_MEDIUM_QUALITY - これは、前のものとよく似た別の帯域制限補間器です。SNR は 97dB、帯域幅は 90% です。変換速度は以前のものよりもはるかに速くなります。
  // SRC_SINC_FASTEST - これは最速の帯域制限補間器であり、SNR が 97dB、帯域幅が 80% です。
  // SRC_ZERO_ORDER_HOLD - ゼロ次ホールド コンバータ (補間値は最後の値と等しい)。品質は悪いですが、変換速度は驚くほど速いです。
  // SRC_LINEAR - 線形コンバーター。こちらも品質は悪いですが、変換速度は驚くほど速いです。		
  src_simple(&VoiceData, SRC_SINC_BEST_QUALITY, 1);
  int ConvertedFrame = VoiceData.output_frames_gen;

  // convert float to short
  short *psConvertedData = new short[ConvertedFrame];
  src_float_to_short_array(pfConvertedData, psConvertedData, ConvertedFrame);

  dstSize = ConvertedFrame * 2;
  const char *pcConvertedData = (const char *)psConvertedData;
  dstData.clear();
  dstData.insert(dstData.end(), pcConvertedData, pcConvertedData+dstSize);

  delete pfData;
  delete pfConvertedData;
  delete psConvertedData;

  return;
}

////////////////////////////////////////////////////////
////////////////////// Config /// //////////////////////
////////////////////////////////////////////////////////
int LoadConfig()
{
  const char *homedir = getenv("HOME");
  if(homedir == NULL){
    homedir = getpwuid(getuid())->pw_dir;
  }
  std::string configfile = std::string(homedir) + std::string("/TTSConfig/ttsconfig.ini");
  VoiceFileDir = std::string(homedir) + std::string("/TTSConfig/voice");
  std::ifstream reading(configfile, std::ios::in);
  json j;
  reading >> j;

  ServerHost = "127.0.0.1";
  if(!j["ReadSpeakerServer"].empty()){
    ServerHost = j["ReadSpeakerServer"];
  }

  ServerPort = 7000;
  if(!j["ReadSpeakerServerPort"].empty()){
    ServerPort = j["ReadSpeakerServerPort"];
  }

  SpeakerName = "YOUR_SPEAKER_NAME";
  if(!j["Speaker"].empty()){
    SpeakerName = j["Speaker"];
  }

  PlaySamplingRate = 22050;
  if(!j["PlaySamplingRate"].empty()){
    int samplingrate = j["PlaySamplingRate"];
    if(samplingrate == 16000) PlaySamplingRate = 16000;
    fprintf(stderr, "Audio Sampling Rate is set to %d\n", PlaySamplingRate);
  }

  HttpServerHost = "localhost";
  if(!j["HttpServerHost"].empty()){
    HttpServerHost = j["HttpServerHost"];
  }
  
  return 0;
}
