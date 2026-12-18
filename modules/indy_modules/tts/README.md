# TTS サーバ

テキストを受け取り、合成した音声（WAV）を HTTP で返すサーバです。音声合成エンジンごとに 2 種類あります。

| ディレクトリ | 音声合成エンジン | 待ち受けポート（既定） | 設定ファイル |
|---|---|---|---|
| `tts_aitalk_server/` | AITalk SDK（株式会社エーアイ） | 15001 | `~/TTSConfig/aitalkconfig.ini` |
| `tts_http_server/` | ReadSpeaker の合成サーバ（`libttsapi` 経由） | 15000 | `~/TTSConfig/ttsconfig.ini` |

音声合成エンジン、ライセンス、音声辞書は、本リポジトリには含まれません。利用者が各自のライセンス契約で用意してください。

## 必要なもの

### 共通
- CMake 3.2 以上、C++20 対応のコンパイラ
- `libsamplerate-dev`、`libsdl2-dev`

```bash
sudo apt-get install libsamplerate-dev libsdl2-dev
```

### tts_aitalk_server
`/opt/AITalk/sdk/aitalk-sdk/` に AITalk SDK を配置します。

| 必要なもの | 配置先 |
|---|---|
| SDK のライブラリとヘッダ | `lib/`、`include/` |
| ライセンスコード | `include/aitalk-sdk/license_code.h` の `ENTER LICENSE CODE` を、契約で発行されたコードに書き換える |
| エンジンのライセンスファイル | `license/aitalk.lic` |
| 音声辞書のライセンスファイル | `license/<音声辞書名>.lic` |
| 言語辞書、音声辞書 | `dic/lang/*.aildic`、`dic/voice/*.aivdic` |

ビルドした実行ファイルにはライセンスコードが埋め込まれます。実行ファイルと `build/` は配布しないでください。

### tts_http_server
- ReadSpeaker の `libttsapi`（`/usr/vt/libtts` に配置）
- 接続先の ReadSpeaker 合成サーバ

## ビルド

```bash
cd tts_aitalk_server   # または tts_http_server
mkdir -p build && cd build
cmake ..
make
```

## 設定

1. `config-sample/TTSConfig/` を `~/TTSConfig/` にコピーします。
2. 設定ファイル内の `/home/USER/` を、実際のホームディレクトリに書き換えます。プログラムは `~` を展開しないので、絶対パスで書いてください。
3. 以下のとおり、環境に合わせて値を変更します。

### tts_aitalk_server

| ファイル | 必須か | 内容 |
|---|---|---|
| `aitalkconfig.ini` | 必須 | ライセンスの場所、既定の話者、待ち受けアドレスなど。キーが欠けていると起動に失敗します。 |
| `aitalk_speaker_setting/<話者キー>.ini` | 既定の話者の分は必須 | 話者ごとの辞書と合成パラメータ。`DefaultSpeaker` で指定した話者の設定が読めないと起動に失敗します。それ以外の話者は、使うものだけ置けば十分です。 |
| `aitalk_udic/keyword_dic/keyword.kdic` | 話者の設定から参照 | キーワード置換辞書（テキスト形式） |
| `aitalk_udic/word_dic/bdic/` | 話者の設定から参照 | ユーザー単語辞書（バイナリ形式）。後述の手順で生成します。 |
| `aitalk_scene_effect_wav/<話者キー>_I_cannot_synthesize.wav` | 任意 | 合成に失敗したときに返す音声。サンプルには含まれないので、使う場合は各自で用意します。無い場合は HTTP 502 とテキストを返します。 |

`aitalkconfig.ini` の主なキー：

| キー | 内容 |
|---|---|
| `AITalkLicenseDir` | ライセンスファイルのディレクトリ |
| `SceneEffectDir` | 合成失敗時の音声を置くディレクトリ |
| `DefaultSpeaker` | 起動時の話者キー（`aitalk_speaker_setting/` の ini の `Key`） |
| `HttpServerHost`、`HttpServerPort` | 待ち受けアドレスとポート |
| `PlaySamplingRate` | 返す音声のサンプリングレート（22050 または 16000） |

### tts_http_server

| ファイル | 必須か | 内容 |
|---|---|---|
| `ttsconfig.ini` | 必須 | 合成サーバの接続先、話者名など |
| `voice/please_implement_tts_server.wav` | 任意 | 合成に失敗したときに返す音声。無い場合は HTTP 502 とテキストを返します。 |

`ttsconfig.ini` の主なキー：

| キー | 内容 |
|---|---|
| `ReadSpeakerServer`、`ReadSpeakerServerPort` | 合成サーバの接続先 |
| `Speaker` | 話者名。購入した音声モデルの名前を指定します。 |
| `HttpServerHost` | 待ち受けアドレス |
| `PlaySamplingRate` | 返す音声のサンプリングレート（22050 または 16000） |

### ユーザー単語辞書の生成（tts_aitalk_server）
1. `aitalk_udic/word_dic/word.wdic` に単語を追加します。書式はファイル冒頭のコメントのとおりです。
2. AITalk SDK に付属するユーザー単語辞書の生成ツールで、`word.wdic` から `bdic/` を生成します。生成手順は SDK のマニュアルを参照してください。

## API

`POST /synthesize` に JSON を送ると、合成した音声（`audio/wave`）を返します。

| キー | 型 | 範囲 | 内容 |
|---|---|---|---|
| `text` | 文字列 | | 読み上げるテキスト |
| `text_ssml` | 文字列 | | SSML のテキスト（tts_http_server のみ。`text` より優先） |
| `text_aitalktag` | 文字列 | | AITalk の制御タグ付きのテキスト（tts_aitalk_server のみ。`text` より優先） |
| `text_aitalkmeta` | 文字列 | | AITalk の中間言語（tts_aitalk_server のみ。最も優先） |
| `tts_volume` | 数値 | 0.0〜2.0（http は 0.0〜5.0） | 音量 |
| `tts_rate` | 数値 | 0.5〜4.0 | 話速 |
| `tts_pitch` | 数値 | 0.5〜2.0 | 高さ |
| `tts_emphasis` | 数値 | 0.0〜2.0 | 抑揚（tts_aitalk_server のみ） |
| `tts_emo_joy`、`tts_emo_angry`、`tts_emo_sad` | 数値 | 0.0〜1.0 | 感情（tts_aitalk_server のみ。対応する話者のみ） |
| `tts_speaker_change` | 文字列 | | 話者キーの切り替え（tts_aitalk_server のみ） |
| `PlaySamplingRate` | 数値 | 22050 / 16000 | 返す音声のサンプリングレート（tts_aitalk_server のみ） |
| `NoWaveHeader` | 真偽値 | | `true` で WAV ヘッダを付けずに PCM のみ返す |
| `FileSave` | 真偽値 | | `true` で合成した音声をカレントディレクトリにも保存する |

例：

```bash
curl -X POST http://localhost:15001/synthesize \
  -d '{"text": "おはようございます。", "tts_rate": 1.2}' -o out.wav
```

| ステータス | 内容 |
|---|---|
| 200 | 合成した音声 |
| 500 | リクエストの JSON にテキストが無い（合成失敗時の音声を返す） |
| 501 | 合成に失敗した（合成失敗時の音声を返す） |
| 502 | 合成に失敗し、合成失敗時の音声ファイルも無い（テキストを返す） |

## サードパーティ
同梱しているライブラリのライセンスは [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) を参照してください。
