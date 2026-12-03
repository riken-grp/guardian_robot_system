#include <iostream>
#include <fstream>
#include <sstream>
#include <fstream>
#include <string>
#include <locale>
#include <vector>
#include <exception>
#include <chrono>

#include <pwd.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <stdarg.h>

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

// AIから提供されているライブラ入りを使用
// /opt/AITalkにインストールされているとすると
// /opt/AITalk/aitalk-sdk/include/aitalk-sdk/license_code.h, core.h, audio_encoder.hをインクルード
#include <aitalk-sdk/license_code.h>
#include <aitalk-sdk/core.h>
#include <aitalk-sdk/audio_encoder.h>

enum TTSError { NO_ERR = 0, JSON_READ_ERR = 1, TTS_ERR = 2, HTTP_ERR = 3 };
  
using json = nlohmann::json;

using namespace httplib;

using namespace std::chrono_literals;

// for TTS
// generated TTS sound is stored in vecPCM
std::vector<char> vecPCM;                     // 合成音声用バッファ
std::vector<char> vecVoice;                   // 再生用音声
std::vector<char> vecPCM_ErrVoice;            // 音声合成できなかったときの音声
volatile bool __TTSandPostResponseFlag = false;
volatile bool __TTSflag;                      // 音声変換を実行中か
bool NoWaveHeaderFlag = false;
std::string TTSID;
std::vector<std::string> vecSpeaker;          // 話者のリスト
int VoiceDataArraySize;                       // 合成音声データバッファサイズ
nlohmann::json SPKSamplingRate;               // 各話者のサンプリングレート
int TTSSamplingRate;
std::string CurrentSpeaker;                   // 現在の話者
std::string AITalkLicenseDir;                 // AITalk License Directory
std::string AITalkWaveSaveDir;                // Directory for saving synthesized voice
std::string PlayerEffectSoundDir;             // Directory for sound to be played
int PlaySamplingRate;

AITalk_Core_Tts *_tts_ptr;                    // Tts instance
AITalk_Core_TtsParameter *_param_ptr;         // Tts Parameter instance

constexpr size_t AUDIO_BUFFER_SIZE = 131072;  // データ受け取り用バッファ (synthesized voice)
char audio_buffer[AUDIO_BUFFER_SIZE];

// for TTS
int AITalkInit();
int AITalkQuit();
AITalkReturnCode TtsCallback(void *userdata, AITalk_Core_TtsOutEventId event_id, void *data);
int TTSCall(std::string& command);
int LoadSpeakerParameter(const char *filename);
int ChangeSpeakerParameter(const char *key);
int TTSText(std::string& text, float volume, float rate, float pitch, float emphasis, float emo_joy, float emo_angry, float emo_sad, bool isTagText, bool FileSaveFlag);
std::string GenerateControlTag(float volume, float rate, float pitch, float emphasis, float emo_joy, float emo_angry, float emo_sad);
void MemoryInit();
int LoadConfig();

//// utility for TTS
bool ReadAudioData(const std::string& filename, std::string& data);
int ReadText(char* szFileName, char** pBuffer);
int WritePCM(const char* szFileName, int nBufSize, char* pBuffer, const char *szMode);
void GenerateCurrentTimeString(std::string& timestring);
bool StringEndWith(std::string& str, const std::string& suffix);
std::string GenerateBasename(const std::string &path);
std::string RemoveExtension(const std::string &path);
std::string GenerateVoiceLicensePath(const char *license_directory, const char *voice_dictionary_path);
int PrintError(AITalkReturnCode code, const char *message);

// sampling rate convert
void SamplingRateConvert(char *srcData, int srcSize, std::vector<char> &dstData, int &dstSize);

// for httplib
void HandlePost(const httplib::Request& req, httplib::Response& res);
std::string HttpServerHost;
int HttpServerPort;

#define WAV_HEADER_SIZE 44
// リニアPCM16ビット、サンプリング周波数22050Hz（モノラル）
// 0x80, 0x3E, 0x00, 0x00,  // サンプリング周波数 = 16000の場合
// 0x00, 0x7D, 0x00, 0x00,  // バイト/秒 = 32000の場合(16kHz 16bit)
unsigned char WavHeaderTemplate[WAV_HEADER_SIZE] = {
    0x52, 0x49, 0x46, 0x46,  // 'RIFF'
    0x00, 0x00, 0x00, 0x00,  // RIFFチャンクのサイズ(size + 12 + 16 + 8)
    0x57, 0x41, 0x56, 0x45,  // 'WAVE'
    0x66, 0x6D, 0x74, 0x20,  // 'fmt'
    0x10, 0x00, 0x00, 0x00,  // fmtチャンクのバイト数 = 16(リニアPCM)
    0x01, 0x00,              // フォーマット = 1(非圧縮PCM)
    0x01, 0x00,              // チャネル数 = 1 (モノラル) 
    0x22, 0x56, 0x00, 0x00,  // サンプリング周波数 = 22050
    0x44, 0xAC, 0x00, 0x00,  // バイト/秒 = 44100
    0x02, 0x00,              // ブロックサイズ = 16bit x 1(モノラル) = 2byte
    0x10, 0x00,              // ビット/サンプル = 16
    0x64, 0x61, 0x74, 0x61,  // 'data'
    0x00, 0x00, 0x00, 0x00   // size (データバイト数)
};

// 変数初期化
void MemoryInit()
{
  vecPCM.clear();
  VoiceDataArraySize = 0;
  vecPCM_ErrVoice.clear();
  __TTSandPostResponseFlag = false;
  TTSID.clear();
  __TTSflag = false;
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

// AITalk SDKコールバック処理の設定
AITalkReturnCode TtsCallback(void *userdata, AITalk_Core_TtsOutEventId event_id, void *data)
{
  switch(event_id){
    // 音声合成の開始
    case AITalk_Core_TtsOutEventId_Begin:
    // 文の音声合成の開始
    case AITalk_Core_TtsOutEventId_BeginSentence:
    // 1文のAI-KANA作成結果の通知
    case AITalk_Core_TtsOutEventId_AIKana:
    // 文の音声合成の終了に対する処理
    case AITalk_Core_TtsOutEventId_EndSentence:
    // タグによる話者切替をした文の音声合成の開始
    case AITalk_Core_TtsOutEventId_SwitchParameterBegin:
    // タグによる話者切替をした文の音声合成の終了
    case AITalk_Core_TtsOutEventId_SwitchParameterEnd:
    default: {
      return AITalkReturnCode_CallbackSuccess;
    }

    // AITalk SDK からのバッファ要求 (BufReq) に対する処理
    // 音声合成結果が収納されるバッファを指定する
    // 音声合成が終了したらそのバッファの中身を処理する
    case AITalk_Core_TtsOutEventId_Bufreq: {
      AITalk_Core_TtsBufreqEventInfo *output = reinterpret_cast<AITalk_Core_TtsBufreqEventInfo *>(data);
      // バッファを指定する
      output->audio_buffer       = audio_buffer;
      output->audio_buffer_size  = AUDIO_BUFFER_SIZE;
      //output->marker_buffer      = marker_buffer;
      //output->marker_buffer_size = MARKER_BUFFER_SIZE;
      return AITalkReturnCode_CallbackSuccess;
    }

    // AITalk SDK からの処理終了通知 (BufDone) に対する処理
    case AITalk_Core_TtsOutEventId_Bufdone: {
      AITalk_Core_TtsBufdoneEventInfo *output = reinterpret_cast<AITalk_Core_TtsBufdoneEventInfo *>(data);
      // output->audio_buffer_sizeには実際に合成されたサイズになっている
      // 音声合成データバッファにデータを書き込む
      // 音声再生がTTS_AUDIO_STOPで停止されたときは、音声合成されても音声合成データバッファにデータを書き込まない
      if((output->audio_buffer_size > 0) && __TTSflag){
        vecPCM.insert(vecPCM.end(), output->audio_buffer, output->audio_buffer + output->audio_buffer_size);
        VoiceDataArraySize += output->audio_buffer_size;
      }
      return AITalkReturnCode_CallbackSuccess;
    }

    // AITalk SDK からの音声合成終了通知に対する処理
    case AITalk_Core_TtsOutEventId_End: {
      __TTSflag = false;
      return AITalkReturnCode_CallbackSuccess;
    }

  } // end of switch(event_id)
}

// 音声合成初期化
int AITalkInit()
{
  AITalkReturnCode _ret_code;

  //AITalk SDK を初期化する
  _ret_code = AITalk_Core_initialize();
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_initialize()");
  }

  // エンジンライセンスファイルのパスを設定する
  const std::string engine_license_path = AITalkLicenseDir + "/aitalk.lic";
  _ret_code = AITalk_Core_EngineLicense_setPath(engine_license_path.c_str());
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_EngineLicense_setPath()");
  }

  // ライセンスコードを設定する (license_code.h で設定します。`ENTER LICENSE CODE` を変更してください)
  _ret_code = AITalk_Core_EngineLicense_setCode(sample::license::code);
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_EngineLicense_setCode()");
  }

  // AITalk SDK のライセンス認証を行う
  _ret_code = AITalk_Core_authenticate();
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_authenticate()");
  }

  // Tts インスタンスを作成する
  _ret_code = AITalk_Core_Tts_new(&_tts_ptr);
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_Tts_new()");
  }

  // parameter インスタンスを作成する
  _ret_code = AITalk_Core_TtsParameter_new(&_param_ptr);
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_TtParameter_new()");
  }

  // マーカー通知のモードを変更する
  // disable: AITalk_Core_MarkerModeId_Disable
  // buffer output: AITalk_Core_MarkerModeId_OutBuffer
  // buffer output & marker event: AITalk_Core_MarkerModeId_CallbackAndBuffer
  //  LipSyncDelay = 0;
  //  if(LipSyncFlag){
  //    AITalkMixedType _value;
  //    _value.int32 = AITalk_Core_MarkerModeId_CallbackAndBuffer;
  //    _ret_code = AITalk_Core_Tts_putKeyValue(_tts_ptr, AITalk_Core_TtsId_LipsyncMarkerMode, NULL, _value);
  //    if(_ret_code != AITalkReturnCode_Ok){
  //      return PrintError(_ret_code, "AITalk_Core_Tts_putKeyValue(AITalk_Core_TtsId_LipsyncMarkerMode...)");
  //    }
  //  }
  
  // 話者の設定を読み込む
  // ~/TTSConfig/aitalk_speaker_settingの下に置いてあると想定
  const char *homedir = getenv("HOME");
  if(homedir == NULL){
    homedir = getpwuid(getuid())->pw_dir;
  }
  std::string inifiledir = std::string(homedir) + std::string("/TTSConfig/aitalk_speaker_setting/");
  DIR *dir;
  struct dirent *diread;
  std::vector<char *> files;
  std::string inifile;
  if((dir = opendir(inifiledir.c_str())) != nullptr){
    while((diread = readdir(dir)) != nullptr){
      inifile = std::string(diread->d_name);
      if(StringEndWith(inifile, ".ini")){
        std::string inifile_fullpath = inifiledir + inifile;
        if(LoadSpeakerParameter(inifile_fullpath.c_str()) != 0){
          return -1;
        }
      }
    }
    closedir(dir);
  }
  // CurrentSpeakerの設定を指定
  if(ChangeSpeakerParameter(CurrentSpeaker.c_str()) != 0){
    fprintf(stderr, "error in ChangeSpeakerParameter\n");
    return -1;
  }

  return 0;
}

// 音声合成終了処理
int AITalkQuit()
{
  AITalkReturnCode _ret_code;

  // Tts インスタンスを削除する
  _ret_code = AITalk_Core_Tts_delete(_tts_ptr);
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_Tts_delete()");
  }
  // AITalk SDK のライセンス認証を外す
  AITalk_Core_deauthenticate();
  // 常に AITalkReturnCode_Ok を返す
  AITalk_Core_finalize();

  return 0;
}

// keyで登録しているspeaker and parametersに変更
int ChangeSpeakerParameter(const char *key)
{
  AITalkReturnCode _ret_code;

  // keyで登録している言語辞書に変更
  _ret_code = AITalk_Core_Tts_selectDefaultKey(_tts_ptr, AITalk_Core_TtsId_LanguageDictionary, key);
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  // keyで登録している音声辞書ライセンスファイルに変更（必要ない？）
  //_ret_code = AITalk_Core_Tts_selectDefaultKey(_tts_ptr, AITalk_Core_TtsId_VoiceDictionaryLicense, key);
  //if(_ret_code != AITalkReturnCode_Ok) return -1;
  // keyで登録している音声辞書に変更
  _ret_code = AITalk_Core_Tts_selectDefaultKey(_tts_ptr, AITalk_Core_TtsId_VoiceDictionary, key);
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  // keyで登録しているParameterに変更
  _ret_code = AITalk_Core_Tts_selectDefaultKey(_tts_ptr, AITalk_Core_TtsId_TtsParameter, key);
  if(_ret_code != AITalkReturnCode_Ok) return -1;

  // config.iniで設定したサンプリングレートより，
  // 話者の設定のサンプリングレートを優先する
  if(!(SPKSamplingRate[key].empty())){
    TTSSamplingRate = SPKSamplingRate[key];
  }

  return 0;
}

// 話者パラメータ読込
int LoadSpeakerParameter(const char *filename)
{
  AITalkReturnCode _ret_code;

  std::string voicedict;

  fprintf(stderr, "loading %s\n", filename);

  std::ifstream reading(filename, std::ios::in);
  json j;
  reading >> j;

  if(j["Key"].empty()) return -1;
  vecSpeaker.push_back(j["Key"]);

  std::string key = vecSpeaker.back();
  AITalkMixedType _value;
  // 言語辞書を読み込む
  if(!(j["LanguageDictionary"].empty())){
    std::string language = j["LanguageDictionary"];
    _value.str = language.c_str();
    _ret_code = AITalk_Core_Tts_putKeyValue(_tts_ptr, AITalk_Core_TtsId_LanguageDictionary, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok){
      return PrintError(_ret_code, "AITalk_Core_Tts_putKeyValue(AITalk_Core_TtsId_LanguageDictionary...)");
    }
  }else{
    return -1;
  }
  // 音声辞書ライセンスファイルを読み込む
  // 音声辞書を読み込む
  if(!(j["VoiceDictionary"].empty())){
    voicedict = j["VoiceDictionary"];
    const std::string _voice_license_path = GenerateVoiceLicensePath(AITalkLicenseDir.c_str(), voicedict.c_str());
    _value.str = _voice_license_path.c_str();
    _ret_code= AITalk_Core_Tts_putKeyValue(_tts_ptr, AITalk_Core_TtsId_VoiceDictionaryLicense, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok){
      return PrintError(_ret_code, "AITalk_Core_Tts_putKeyValue(AITalk_Core_TtsId_VoiceDictionaryLicense...)");
    }
    _value.str = voicedict.c_str();
    _ret_code= AITalk_Core_Tts_putKeyValue(_tts_ptr, AITalk_Core_TtsId_VoiceDictionary, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok){
      return PrintError(_ret_code, "AITalk_Core_Tts_putKeyValue(AITalk_Core_TtsId_VoiceDictionary...)");
    }
  }else{
    return -1;
  }

  // 話者名を取得する
  AITalk_Core_VoiceDictionaryMetaContainer *_voice_ptr;
  _ret_code = AITalk_Core_VoiceDictionaryMetaContainer_new(&_voice_ptr, voicedict.c_str());
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  const char *_name;	
  _ret_code = AITalk_Core_VoiceDictionaryMetaContainer_getName(_voice_ptr, &_name);
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  // 性別を取得する
  const char *_gender;	
  _ret_code = AITalk_Core_VoiceDictionaryMetaContainer_getGender(_voice_ptr, &_gender);
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  int SamplingRate;
  // サンプリングレートを取得する
  _ret_code = AITalk_Core_VoiceDictionaryMetaContainer_getRate(_voice_ptr, &SamplingRate);
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  // STYLE タグの COLOR 属性値で指定できるラベル一覧を取得する
  const char *_labels;
  _ret_code = AITalk_Core_VoiceDictionaryMetaContainer_getStyleColorLabels(_voice_ptr, &_labels);
  if(_ret_code != AITalkReturnCode_Ok) return -1;
  
  _ret_code = AITalk_Core_VoiceDictionaryMetaContainer_delete(_voice_ptr);
  fprintf(stderr, "speaker %s\n", _name);
  fprintf(stderr, "gender of speaker %s\n", _gender);
  fprintf(stderr, "sampling rate of synthesized voice %d Hz\n", SamplingRate);
  fprintf(stderr, "speaker's style includes %s\n", _labels);
  SPKSamplingRate[key.c_str()] = SamplingRate;

  std::string stylelabel = std::string(_labels);
  bool isJoy = false;
  bool isAngry = false;
  bool isSad = false;
  if(stylelabel.find('J') != std::string::npos) isJoy = true;
  if(stylelabel.find('A') != std::string::npos) isAngry = true;
  if(stylelabel.find('S') != std::string::npos) isSad = true;

  // ユーザー単語辞書を読み込む
  if(!(j["UserWordDicDir"].empty())){
    std::string UserWordDicDir = j["UserWordDicDir"];
    _value.str = UserWordDicDir.c_str();
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_UserWordDictionary, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter User Word Dictionary Dir: %s\n", UserWordDicDir.c_str());
  }else{
    return -1;
  }
  // ユーザーキーワード置換辞書を読み込む
  if(!(j["UserKeywordDic"].empty())){
    std::string UserKeywordDic = j["UserKeywordDic"];
    _value.str = UserKeywordDic.c_str();
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_UserKeywordReplacementDictionary, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter User Keyword Dictionary: %s\n", UserKeywordDic.c_str());
  }else{
    return -1;
  }
  // コンテキスト
  if(!(j["Context"].empty())){
    int context = j["Context"];
    _value.int32 = context;
    if(context < 1 || context > 2) _value.int32 = 1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_Context, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Context: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 開始ポーズ長
  if(!(j["WaitTimeBeginText"].empty())){
    int waittimebeg = j["WaitTimeBeginText"];
    _value.int32 = waittimebeg;
    if(waittimebeg < 0) _value.int32 = 0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitTime_BeginText, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter WaitTime BeginText: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 終了ポーズ長
  if(!(j["WaitTimeEndText"].empty())){
    int waittimeend = j["WaitTimeEndText"];
    _value.int32 = waittimeend;
    if(waittimeend < -1 || waittimeend > 65535) _value.int32 = -1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitTime_EndText, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter WaitTime EndText: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 微ポーズ長
  if(!(j["WaitTimeShortText"].empty())){
    int waittimeshort = j["WaitTimeShortText"];
    _value.int32 = waittimeshort;
    if(waittimeshort < 0) _value.int32 = 80;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitTime_ShortText, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter WaitTime ShortText: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 短ポーズ長
  if(!(j["WaitTimeMiddleText"].empty())){
    int waittimemid = j["WaitTimeMiddleText"];
    _value.int32 = waittimemid;
    if(waittimemid < 0) _value.int32 = 150;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitTime_MiddleText, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter WaitTime MiddleText: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 長ポーズ長
  if(!(j["WaitTimeLongText"].empty())){
    int waittimelong = j["WaitTimeLongText"];
    _value.int32 = waittimelong;
    if(waittimelong < 0) _value.int32 = 370;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitTime_LongText, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter WaitTime LongText: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 文末ポーズ長
  if(!(j["WaitTimeEos"].empty())){
    int waittimeeos = j["WaitTimeEos"];
    _value.int32 = waittimeeos;
    if(waittimeeos < 0 || waittimeeos > 65535) _value.int32 = 800;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitTime_Eos, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter WaitTime End of Sentencet: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 終了ポーズ有無
  if(!(j["WaitLast"].empty())){
    int waitlast = j["WaitLast"];
    _value.int32 = waitlast;
    if(waitlast < 1 || waitlast > 2) _value.int32 = 1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_WaitLast, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Wait Last: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 音量 (float)
  if(!(j["Volume"].empty())){
    float volume = j["Volume"];
    _value.floating = volume;
    if(volume < 0.0 || volume > 2.0) _value.floating = 1.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_Volume, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Volume: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // 話速 (float)
  if(!(j["Rate"].empty())){
    float rate = j["Rate"];
    _value.floating = rate;
    if(rate < 0.5 || rate > 4.0) _value.floating = 1.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_Rate, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Rate: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // ピッチ (float)
  if(!(j["Pitch"].empty())){
    float pitch = j["Pitch"];
    _value.floating = pitch;
    if(pitch < 0.5 || pitch > 2.0) _value.floating = 1.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_Pitch, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Pitch: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // 抑揚 (float)
  if(!(j["Emphasis"].empty())){
    float emphasis = j["Emphasis"];
    _value.floating = emphasis;
    if(emphasis < 0.0 || emphasis > 2.0) _value.floating = 1.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_Emphasis, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Emphasis: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // 一文の長さ上限 (Byte)
  if(!(j["SentenceMaxLength"].empty())){
    int sentenselen = j["SentenceMaxLength"];
    _value.int32 = sentenselen;
    if(sentenselen < 25 || sentenselen > 2500) _value.int32 = 2500;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_SentenceMaxLength, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Sentence Max Length: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // コンプレッサーの動作モード
  if(!(j["CompressorMode"].empty())){
    int compmode = j["CompressorMode"];
    _value.int32 = compmode;
    if(compmode < 1 || compmode > 2) _value.int32 = 1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_CompressorMode, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Compressor Mode: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // マスター音量 (float)
  if(!(j["MasterVolume"].empty())){
    float mastervol = j["MasterVolume"];
    _value.floating = mastervol;
    if(mastervol < 0.0) _value.floating = 1.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_MasterVolume, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Master Volume: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // ルビ機能有効無効
  if(!(j["UseRuby"].empty())){
    int ruby = j["UseRuby"];
    _value.int32 = ruby;
    if(ruby < 1 || ruby > 2) _value.int32 = 1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_UseRuby, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Use Ruby: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 感情
  if(isJoy | isAngry | isSad){
    std::string stylecolor, stylej, stylea, styles;
    if(!(j["StyleColor"]["J"].empty())){
      float valjoy = j["StyleColor"]["J"];
      if(valjoy < 0.0 || valjoy > 1.0) valjoy = 0.5;
      stylej = "J:" + std::to_string(valjoy);
    }
    if(!(j["StyleColor"]["A"].empty())){
      float valangry = j["StyleColor"]["A"];
      if(valangry < 0.0 || valangry > 1.0) valangry = 0.5;
      stylea = "A:" + std::to_string(valangry);
    }
    if(!(j["StyleColor"]["S"].empty())){
      float valsad = j["StyleColor"]["S"];
      if(valsad < 0.0 || valsad > 1.0) valsad = 0.5;
      styles = "S:" + std::to_string(valsad);
    }
    stylecolor = stylej+stylea+styles;
    _value.str = stylecolor.c_str();
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_StyleColor, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "set style %s\n", stylecolor.c_str());
  }
  // ポーズ長推定機能
  if(!(j["EstimatePause"].empty())){
    int estimatepause = j["EstimatePause"];
    _value.int32 = estimatepause;
    if(estimatepause < 1 || estimatepause > 2) _value.int32 = 1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_EstimatePause, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Estimate Pause: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 話速によるポーズ長調整機能
  if(!(j["FixedPause"].empty())){
    int fixedpause = j["FixedPause"];
    _value.int32 = fixedpause;
    if(fixedpause  < 1 || fixedpause > 2) _value.int32 = 1;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_FixedPauseSettings, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Fixed Pause: %d\n", _value.int32);
  }else{
    return -1;
  } 
  // 話速下限値 (float)
  if(!(j["RateMin"].empty())){
    float ratemin = j["RateMin"];
    _value.floating = ratemin;
    if(ratemin < 0.5 || ratemin > 4.0) _value.floating = 0.5;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_RateMin, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Minimum Rate: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // 話速上限値 (float)
  if(!(j["RateMax"].empty())){
    float ratemax = j["RateMax"];
    _value.floating = ratemax;
    if(ratemax < 0.5 || ratemax > 4.0) _value.floating = 4.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_RateMax, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Maximum Rate: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // ピッチ下限値 (float)
  if(!(j["PitchMin"].empty())){
    float pitchmin = j["PitchMin"];
    _value.floating = pitchmin;
    if(pitchmin < 0.5 || pitchmin > 2.0) _value.floating = 0.5;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_PitchMin, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Minumum Pitch: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // ピッチ上限値 (float)
  if(!(j["PitchMax"].empty())){
    float pitchmax = j["PitchMax"];
    _value.floating = pitchmax;
    if(pitchmax < 0.5 || pitchmax > 2.0) _value.floating = 2.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_PitchMax, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Maximum Pitch: %f\n", _value.floating);
  }else{
    return -1;
  } 
  // 抑揚上限値 (float)
  if(!(j["EmphasisMax"].empty())){
    float emphasismax = j["EmphasisMax"];
    _value.floating = emphasismax;
    if(emphasismax < 0.0 || emphasismax > 2.0) _value.floating = 2.0;
    _ret_code = AITalk_Core_TtsParameter_putKeyValue(_param_ptr, AITalk_Core_TtsParameterId_EmphasisMax, key.c_str(), _value);
    if(_ret_code != AITalkReturnCode_Ok) return -1;
    fprintf(stderr, "parameter Maximum Emphasis: %f\n", _value.floating);
  }else{
    return -1;
  }
  // 読み込んだparameterをTts instanceにkeyで登録
  _value.any = _param_ptr;
  _ret_code= AITalk_Core_Tts_putKeyValue(_tts_ptr, AITalk_Core_TtsId_TtsParameter, key.c_str(), _value);
  if(_ret_code != AITalkReturnCode_Ok){
    return PrintError(_ret_code, "AITalk_Core_Tts_putKeyValue(AITalk_Core_TtsId_TtsParameter...)");
  }

  return 0;  
}

// 指定した合成パラメータで制御タグを生成する
std::string GenerateControlTag(float volume, float rate, float pitch, float emphasis, float emo_joy, float emo_angry, float emo_sad)
{
  std::string controltag;
  std::string tag;

  // 音量タグ
  // example <S>#[[VOLUME abslevel=1.50]]シ^ロ!イ|ハ^ナ!ガ|_サ^イテイル<F>
  if(volume < 0.0 || volume > 2.0) volume = 1.0;
  tag = std::string("#[[VOLUME abslevel=") + std::to_string(volume) + std::string("]]");
  controltag += tag;

  // 話速タグ
  // example <S>#[[RATE absspeed=1.75]]シ^ロ!イ|ハ^ナ!ガ|_サ^イテイル<F>
  if(rate < 0.5 || rate > 4.0) rate = 1.0;
  tag = std::string("#[[RATE absspeed=") + std::to_string(rate) + std::string("]]");
  controltag += tag;

  // ピッチタグ
  // example <S>#[[PITCH abslevel=1.25]]シ^ロ!イ|ハ^ナ!ガ|_サ^イテイル<F>
  if(pitch < 0.5 || pitch > 2.0) pitch = 1.0;
  tag = std::string("#[[PITCH abslevel=") + std::to_string(pitch) + std::string("]]");
  controltag += tag;

  // 抑揚タグ
  // example <S>#[[EMPH abslevel=1.85]]シ^ロ!イ|ハ^ナ!ガ|_サ^イテイル<F>
  if(emphasis < 0.0 || emphasis > 2.0) emphasis = 1.0;
  tag = std::string("#[[EMPH abslevel=") + std::to_string(emphasis) + std::string("]]");
  controltag += tag;

  // 感情タグ
  // example <S>#[[STYLE color=J:0.65,A:0.20,S:0.15]]シ^ロ!イ|ハ^ナ!ガ|_サ^イテイル<F>
  std::string stylej, stylea, styles;
  if(emo_joy < 0.0 || emo_joy > 1.0) emo_joy = 0.0;
  stylej = std::string("J:") + std::to_string(emo_joy) + std::string(",");

  if(emo_angry < 0.0 || emo_angry > 1.0) emo_angry = 0.0;
  stylea = std::string("A:") + std::to_string(emo_angry) + std::string(",");

  if(emo_sad < 0.0 || emo_sad > 1.0) emo_sad = 0.0;
  styles = std::string("S:") + std::to_string(emo_sad);
  tag = std::string("#[[STYLE color=") + stylej + stylea + styles + std::string("]]");
  controltag += tag;

  return controltag;
}

// 音声パラメータでタグを生成して、TTS開始
// textにtagが入っているかどうかに関係なく同じ処理をする
// textが中間言語なら #[[TOI type=ai-kana]]、#[[TOI type=default]]で囲む
int TTSText(std::string& text, float volume, float rate, float pitch, float emphasis, float emo_joy, float emo_angry, float emo_sad, bool isTagText, bool FileSaveFlag)
{
  std::string textwithtag = GenerateControlTag(volume, rate, pitch, emphasis, emo_joy, emo_angry, emo_sad);
  if(isTagText) textwithtag += std::string("#[[TOI type=ai-kana]]");
  textwithtag += text;
  if(isTagText) textwithtag += std::string("#[[TOI type=default]]");
  textwithtag += std::string("#[[REVERT]]");

  AITalkReturnCode _ret_code;
  // この関数を呼び出す前に、MemoryInit()を行っておくこと
  __TTSflag = true;
  _ret_code = AITalk_Core_Tts_run(_tts_ptr, textwithtag.c_str(), &TtsCallback, nullptr);
  if(_ret_code != AITalkReturnCode_Ok){
    PrintError(_ret_code, "AITalk_Core_Tts_run()");
    std::string timestring;
    GenerateCurrentTimeString(timestring);
    FILE *fp;
    fp = fopen("TTSServer_ErrorLog.txt", "a");
    fprintf(fp, "%s: Error in AITalk_Core_Tts_run().\n", timestring.c_str());
    fclose(fp);
    return TTS_ERR;
  }

  // AITalk_Core_Tts_runで設定したコールバック関数の中で、TTSが終了したら、__TTSflagをfalseに変えるので、それを待つ
  std::chrono::system_clock::time_point t_start, t_now;
  double elapsed;
  t_start = std::chrono::system_clock::now();
  while(1){
    if(__TTSflag == false) break;
    usleep(1000);
    t_now = std::chrono::system_clock::now();
    elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(t_now-t_start).count(); // 経過時間をミリ秒に変換
    if(elapsed > 10000){
      fprintf(stderr, "TTS process took too much time. Something is wrong.\n");
      std::string timestring;
      GenerateCurrentTimeString(timestring);
      FILE *fp;
      fp = fopen("TTSServer_ErrorLog.txt", "a");
      fprintf(fp, "%s: TTS process took too much time.\n", timestring.c_str());
      fclose(fp);
      return TTS_ERR;
    }
  }

  fprintf(stderr, "Utterance: %s\n", text.c_str());
  fprintf(stderr, "Voice Length %d\n", VoiceDataArraySize);

  // 出力結果はvecPCMに格納されている
  // 出力結果には、WAVEフォーマット用のヘッダが入っていない
  vecVoice.clear();
  // TTSが22050Hzで再生を16000Hzに指定していた場合
  bool isConvert = false;
  if(PlaySamplingRate == 16000 && TTSSamplingRate == 22050) isConvert = true;
  char *srcData = vecPCM.data();
  int srcSize = VoiceDataArraySize;
  std::vector<char> dstData;
  int dstSize;
  if(isConvert){
    SamplingRateConvert(srcData, srcSize, dstData, dstSize);
    fprintf(stderr, "Original Data Size:%d, Converted Data Size:%d\n", srcSize, dstSize);
  }
  
  if(NoWaveHeaderFlag){
    // ヘッダが必要なければ
    if(isConvert){
      // 22050Hzから16000Hzに変換していれば
      vecVoice.insert(vecVoice.end(), dstData.begin(), dstData.end());
    }else{
      // サンプリングレート変換してなければ
      vecVoice.insert(vecVoice.end(), vecPCM.begin(), vecPCM.end());
    }
  }else{
    // ヘッダが必要なら    
    char WavHeader[WAV_HEADER_SIZE];
    memcpy(WavHeader, WavHeaderTemplate, WAV_HEADER_SIZE);
    int wavdatasize;
    if(isConvert) wavdatasize = dstSize;
    else          wavdatasize = VoiceDataArraySize;
    int filesize = wavdatasize + WAV_HEADER_SIZE - 8;
    // ファイルサイズ（先頭の２バイト以降のサイズ）
    WavHeader[4] = (filesize >> 0)  & 0xff;
    WavHeader[5] = (filesize >> 8)  & 0xff;
    WavHeader[6] = (filesize >> 16) & 0xff;
    WavHeader[7] = (filesize >> 24) & 0xff;
    // データサイズ
    filesize = wavdatasize;
    WavHeader[40] = (filesize >> 0) & 0xff;
    WavHeader[41] = (filesize >> 8) & 0xff;
    WavHeader[42] = (filesize >> 16) & 0xff;
    WavHeader[43] = (filesize >> 24) & 0xff;
    // サンプリングレート
    WavHeader[24] = (PlaySamplingRate >> 0)  & 0xff;
    WavHeader[25] = (PlaySamplingRate >> 8)  & 0xff;
    WavHeader[26] = (PlaySamplingRate >> 16) & 0xff;
    WavHeader[27] = (PlaySamplingRate >> 24) & 0xff;
    // バイト／秒
    WavHeader[28] = ((PlaySamplingRate * (16 / 8)) >> 0)  & 0xff;
    WavHeader[29] = ((PlaySamplingRate * (16 / 8)) >> 8)  & 0xff;
    WavHeader[30] = ((PlaySamplingRate * (16 / 8)) >> 16) & 0xff;
    WavHeader[31] = ((PlaySamplingRate * (16 / 8)) >> 24) & 0xff;

    vecVoice.insert(vecVoice.end(), WavHeader, WavHeader+WAV_HEADER_SIZE);
    if(isConvert){
      // 22050Hzから16000Hzに変換していれば
      vecVoice.insert(vecVoice.end(), dstData.begin(), dstData.end());
    }else{
      // サンプリングレート変換してなければ
      vecVoice.insert(vecVoice.end(), vecPCM.begin(), vecPCM.end());
    }
  }

  if(FileSaveFlag){
    // ファイルに出力する場合の例
    std::string filename = TTSID + ".wav";
    std::string output_mode = "ab";
    WritePCM(filename.c_str(), vecVoice.size(), (char *)(&(vecVoice[0])), output_mode.c_str());
    fprintf(stderr, "%s is generated\n", filename.c_str());
  }

  return NO_ERR;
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

// example
//{
//  "text_ssml": "<speak>今日はとても<emphasis level=\\\"strong\\\">寒かった</emphasis>です。</speak>",
//  "text": "おはようございます。",
//  "text_aitalktag": "#[[PITCH abslevel=1.25]]おはようございます",
//  "text_aitalkmeta": "<S>シ^ロ!イ|ハ^ナ!ガ|_サ^イテイル<F>"
//  "tts_volume": 1.3,
//  "tts_rate": 1.0,
//  "tts_pitch": 1.2,
//  "tts_emphasis = 1.2,
//  "tts_emo_joy": 0.9,
//  "tts_emo_angry": 0.0,
//  "tts_emo_sad": 0.1
//}
// 優先度は, text_aitalkmeta > text_aitalktag > text
// どれも含まれていなかったらエラーを返す
int TTSCall(std::string& command)
{
  json j = json::parse(command);

  int retVal = NO_ERR;
  
  // "text","text_aitalktag","text_aitalkmeta"のキーは優先的に処理する
  bool isUtteranceKey = !j["text"].empty();
  bool isUtteranceTagKey = !j["text_aitalktag"].empty();
  bool isUtteranceMetaKey = !j["text_aitalkmeta"].empty();

  // Volume 0-2.0
  float volume = 1.0;
  if(!(j["tts_volume"].empty())){
    volume = j["tts_volume"];
    if(volume < 0.0) volume = 0.0;
    else if(volume > 2.0) volume = 2.0;
  }

  // Rate 0.5-4.0
  float rate = 1.0;
  if(!(j["tts_rate"].empty())){
    rate = j["tts_rate"];
    if(rate < 0.5) rate = 0.5;
    else if(rate > 4.0) rate = 4.0;
  }

  // Pitch 0.5-2.0
  float pitch = 1.0;
  if(!(j["tts_pitch"].empty())){
    pitch = j["tts_pitch"];
    if(pitch < 0.5) pitch = 0.5;
    else if(pitch > 2.0) pitch = 2.0;
  }

  // Emphasis 0.0-2.0
  float emphasis = 1.0;
  if(!(j["tts_emphasis"].empty())){
    emphasis = j["tts_emphasis"];
    if(emphasis < 0.0) emphasis = 0.0;
    else if(emphasis > 2.0) emphasis = 2.0;
  }

  // Emotion Joy 0.0-1.0
  float emo_joy = 0.0;
  if(!(j["tts_emo_joy"].empty())){
    emo_joy = j["tts_emo_joy"];
    if(emo_joy < 0.0) emo_joy = 0.0;
    else if(emo_joy > 1.0) emo_joy = 1.0;
  }

  // Emotion Angry 0.0-1.0
  float emo_angry = 0.0;
  if(!(j["tts_emo_angry"].empty())){
    emo_angry = j["tts_emo_angry"];
    if(emo_angry < 0.0) emo_angry = 0.0;
    else if(emo_angry > 1.0) emo_angry = 1.0;
  }

  // Emotion Sad 0.0-1.0
  float emo_sad = 0.0;
  if(!(j["tts_emo_sad"].empty())){
    emo_sad = j["tts_emo_sad"];
    if(emo_sad < 0.0) emo_sad = 0.0;
    else if(emo_sad > 1.0) emo_sad = 1.0;
  }

  // speaker change
  if(!(j["tts_speaker_change"].empty())){
    std::string new_speaker = j["tts_speaker_change"];
    if(new_speaker != CurrentSpeaker){
      if(ChangeSpeakerParameter(new_speaker.c_str()) != 0){
        fprintf(stderr, "error in ChangeSpeakerParameter\n");
      }else{
	fprintf(stderr, "speaker is changed from %s to %s\n", CurrentSpeaker.c_str(), new_speaker.c_str());
	CurrentSpeaker = new_speaker;
      }
    }
  }

  if(!j["PlaySamplingRate"].empty()){
    int rate_tmp = j["PlaySamplingRate"];
    if(rate_tmp == 22050 || rate_tmp == 16000) PlaySamplingRate = rate_tmp;
    fprintf(stderr, "play sampling rate is changed to %d\n", PlaySamplingRate);
  }
  
  bool FileSaveFlag = false;
  if(!(j["FileSave"].empty())){
    FileSaveFlag = j["FileSave"];
  }

  NoWaveHeaderFlag = false;
  if(!(j["NoWaveHeader"].empty())){
    NoWaveHeaderFlag = j["NoWaveHeader"];
  }

  // 中間言語を指定してきていたら isTagText = true とする
  bool isTagText = false;

  if(isUtteranceMetaKey){
    std::string tag_text = j["text_aitalkmeta"];
    isTagText = true;
    if(!__TTSandPostResponseFlag){
      MemoryInit();
      GenerateCurrentTimeString(TTSID);
      __TTSandPostResponseFlag = true;
      retVal = TTSText(tag_text, volume, rate, pitch, emphasis, emo_joy, emo_angry, emo_sad, isTagText, FileSaveFlag);
      __TTSandPostResponseFlag = false;
    }
  }else if(isUtteranceTagKey){
    std::string tag_text = j["text_aitalktag"];
    //    isTagText = true;
    if(!__TTSandPostResponseFlag){
      MemoryInit();
      GenerateCurrentTimeString(TTSID);
      __TTSandPostResponseFlag = true;
      retVal = TTSText(tag_text, volume, rate, pitch, emphasis, emo_joy, emo_angry, emo_sad, isTagText, FileSaveFlag);
      __TTSandPostResponseFlag = false;
    }
  }else if(isUtteranceKey){
    std::string text = j["text"];
    if(!__TTSandPostResponseFlag){
      MemoryInit();
      GenerateCurrentTimeString(TTSID);
      __TTSandPostResponseFlag = true;
      retVal = TTSText(text, volume, rate, pitch, emphasis, emo_joy, emo_angry, emo_sad, isTagText, FileSaveFlag);
      __TTSandPostResponseFlag = false;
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
  if(TTSerror == NO_ERR){    
    res.status = 200;
    res.set_content_provider(
      vecVoice.size(),
      "audio/wave", 
      [](size_t offset, size_t length, httplib::DataSink& sink){
        sink.write(&vecVoice[offset], length);
        return true;
      }
    );
    res.set_header("Content-Type", "audio/wave");
    fprintf(stderr, "Audio data [size %d] was sent\n", (int)vecVoice.size());
  }else{
    if(TTSerror == TTS_ERR){
      res.status = 501; // AITalk Synthesize Error
    }else{
      res.status = 500; // Internal Server Error
    }
    std::string VoiceFile = PlayerEffectSoundDir + std::string("/") + CurrentSpeaker + std::string("_I_cannot_synthesize.wav");    
    std::string ErrorVoice;
    if(!ReadAudioData(VoiceFile, ErrorVoice)){
      res.status = 502; // No Error Voice
      res.set_content("Failed to synthesize voice", "text/plain");
      fprintf(stderr, "Failed to synthesize voice (no audio data was sent)\n");
    }else{
      // エラーメッセージを発話するためのファイルは、AITalkで作成したWavファイルを仮定
      // ヘッダサイズは44バイト
      int HeaderSize = WAV_HEADER_SIZE;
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
    }
  }
}

int main(int argc, char * argv[])
{
  if(LoadConfig() < 0){
    std::cerr << "Config file load error" << std::endl;
  }
  MemoryInit();

  if(AITalkInit() != 0){
    fprintf(stderr, "error in AITalkInit()\n");
    return 1;
  }
  
  Server svr;

  std::cerr << "start tts http server" << std::endl;
  svr.Post("/synthesize", HandlePost);
  svr.listen(HttpServerHost.c_str(), HttpServerPort);
  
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
// Config読込
// ~/TTSConfig/aitalkconfig.iniにあると想定
int LoadConfig()
{
  const char *homedir = getenv("HOME");
  if(homedir == NULL){
    homedir = getpwuid(getuid())->pw_dir;
  }
  std::string configfile = std::string(homedir) + std::string("/TTSConfig/aitalkconfig.ini");
  std::ifstream reading(configfile, std::ios::in);
  json j;
  reading >> j;

  if(j["AITalkLicenseDir"].empty()) return -1;
  AITalkLicenseDir = j["AITalkLicenseDir"];
  fprintf(stderr, "AITalk icense directory: %s\n", AITalkLicenseDir.c_str());

  if(j["WaveSaveDir"].empty()) return -1;
  AITalkWaveSaveDir = j["WaveSaveDir"];
  fprintf(stderr, "Wave file save directory: %s\n", AITalkWaveSaveDir.c_str());

  if(j["SceneEffectDir"].empty()) return -1;
  PlayerEffectSoundDir = j["SceneEffectDir"];
  fprintf(stderr, "Effect sould directory: %s\n", PlayerEffectSoundDir.c_str());

  if(j["DefaultSpeaker"].empty()) return -1;
  CurrentSpeaker = j["DefaultSpeaker"];
  fprintf(stderr, "default speaker %s\n", CurrentSpeaker.c_str());

  HttpServerHost = "localhost";
  if(!j["HttpServerHost"].empty()){
    HttpServerHost = j["HttpServerHost"];
  }

  HttpServerPort = 15001;
  if(!j["HttpServerPort"].empty()){
    HttpServerPort = j["HttpServerPort"];
  }

  // 22.05kHzで合成した音声を16KHzで再生した場合に、PlaySamplingRateを16000に設定する
  PlaySamplingRate = 22050;
  if(!j["PlaySamplingRate"].empty()){
    int rate_tmp = j["PlaySamplingRate"];
    if(rate_tmp == 22050 || rate_tmp == 16000) PlaySamplingRate = rate_tmp;
  }
  
  return 0;
}

////////////////////////////////////////////////////////
////////////////////// utility /////////////////////////
////////////////////////////////////////////////////////
// 文字列の末尾が特定の文字列かどうかを調べる
bool StringEndWith(std::string& str, const std::string& suffix)
{
  size_t len1 = str.size();
  size_t len2 = suffix.size();
  return len1 >= len2 && str.compare(len1 - len2, len2, suffix) == 0;
}

// ディレクトリを取り除いたファイル名文字列を作る関数
std::string GenerateBasename(const std::string &path)
{
  const char _seq_set[] = "/";
  const std::size_t _sep_pos = path.find_last_of(_seq_set);
  const std::size_t _basename_pos = _sep_pos == std::string::npos ? 0 : (_sep_pos + 1);
  return path.substr(_basename_pos);
}

// 拡張子を取り除く関数
std::string RemoveExtension(const std::string &path)
{
  const std::size_t _dot_pos = path.find_last_of(".");
  const std::string _removed = path.substr(0, _dot_pos);
  return _removed;
}

// 音声辞書ライセンスファイルパスを生成する関数
std::string GenerateVoiceLicensePath(const char *license_directory, const char *voice_dictionary_path)
{
  const std::string _voice_basename   = GenerateBasename(voice_dictionary_path);
  const std::string _license_filename = RemoveExtension(_voice_basename) + ".lic";
  std::stringstream _ss;
  _ss << license_directory << "/" << _license_filename;
  return _ss.str();
}

// エラーを出力する関数
int PrintError(AITalkReturnCode code, const char *message)
{
  fprintf(stderr, "error code %d: %s\n", code, message);
  return -1;
}
