# guardian_robot_system

自律対話ロボット「Indy」を動かすためのソフトウェア一式です。  
また、本リポジトリの機能を使った別のロボットシステム「robodj」も含みます。

初めて利用する場合は、まず[はじめに](docs/はじめに/はじめに.md)を読んでください。システムでできること、必要なマシン、システム構成のブロック図、資料の読み進め方をまとめています。

|システム|概要|必要なマシン|
|---|---|---|
|Indy|自律対話ロボット|ロボット搭載マシン + サーバマシン|
|robodj|2台のロボットによる会話システム|robodj + サーバマシン(MongoDB・時刻同期のみ)|

※Indyを動かすには、ロボット搭載マシンとサーバマシンの両方の構築が必要です。robodjの構築は不要です。  
※robodjを動かす場合も、MongoDBはサーバマシン上に構築します(robodj用のMongoDB)。  
※MongoDBは、設定DB(シナリオ管理とロボットの設定。全ロボットで1つ)と、ロボットDB(ロボットごとに1つ)の2種類です。サーバマシンで対話式のツール(`setup/mongo_docker/setup_mongo.sh`)を実行して構築します([setup/mongo_docker/README.md](setup/mongo_docker/README.md)参照)。

## ドキュメント一覧

|種類|ドキュメント|内容|
|---|---|---|
|はじめに|[はじめに](docs/はじめに/はじめに.md)|システムでできること、必要なマシン、システム構成のブロック図、資料の読み進め方(初めて利用する場合に最初に読む)|
|手順書|[サーバマシン構築](docs/手順書/サーバマシン構築.md)|サーバマシンの構築手順(Indy・robodj共通。MongoDB、時刻同期サーバを含む)|
|手順書|[indy_ロボット搭載マシン構築](docs/手順書/indy_ロボット搭載マシン構築.md)|ロボット搭載マシンの構築手順(Indy。ネットワーク接続、地図の作成を含む)|
|手順書|[robodj構築](docs/手順書/robodj構築.md)|robodjの構築手順(robodjを使う場合のみ)|
|マニュアル|[Indyマニュアル](docs/マニュアル/Indyマニュアル.md)|起動・終了、基本操作(移動、腕・首・腰、音量、充電)、設定の変更(パラメータ、シナリオ、地図・姿勢・目の画像)、トラブル対応|
|仕様書|[Indyソフトウェア仕様書](docs/仕様書/Indyソフトウェア仕様書.md)|ソフトウェア構成(起動スクリプトの一覧)、マシン間の通信、MongoDBのデータ構成|
|仕様書|[amr_ros_driver仕様書](docs/仕様書/amr_ros_driver仕様書.md)|ローバのドライバ(amr_ros_driver)のROSインターフェース(ドライバのソースコードは含まない)|
|仕様書|[Indyハードウェア仕様書](docs/仕様書/Indyハードウェア仕様書.md)|ロボット本体の機器構成、背面パネル、充電|
|仕様書|[Indyシステム構成図.drawio](docs/仕様書/Indyシステム構成図.drawio)|システム構成図(ハードウェアから各機能が動くまでの流れ。draw.ioで開く)|

※構築はサーバマシンから行います。他のマシンはサーバマシン上のMongoDBに接続して動作します。  
※各パッケージ・ツールの詳細は、それぞれのフォルダのREADME.mdを参照してください。

## フォルダ構成

```
guardian_robot_system/
├── docs/                   ドキュメント
│   ├── はじめに/            システムの概要、システム構成のブロック図、資料の読み進め方
│   ├── 手順書/              マシンごとの構築手順書
│   ├── マニュアル/          運用マニュアル
│   └── 仕様書/              ソフトウェア仕様書、ハードウェア仕様書、amr_ros_driver仕様書
├── ros2_ws/                ROS 2ワークスペース(colcon buildでビルド)
│   └── indy/               Indyの各ROS 2パッケージ
├── modules/                ROS 2以外のモジュール
│   ├── module_launch/      起動スクリプト(tmuxセッションで一括起動・停止)
│   ├── scenario_manager/   シナリオ管理(rism2)
│   ├── pyindy/             各モジュールが共通で使用するPythonライブラリ
│   └── indy_modules/       会話ログ配信(chat_monitor)、ロボットの状態表示・操作画面(indyxe_viewer)、音声合成サーバ(tts)、mic2sock、tmux設定などのツール
├── setup/                  環境構築用の設定
│   ├── mongo_docker/       MongoDB(Docker)の構築ツール(setup_mongo.sh)と標準データ
│   ├── container_image/    サーバマシン用Apptainerコンテナの定義
│   └── ros2/zenoh/         マシン間通信(zenoh-bridge-ros2dds)の設定
├── tools/
│   └── bin/                運用ツール(状態確認、ナビゲーション操作など)
├── indy.env.sample         環境変数設定のサンプル(~/indy.envにコピーして使用)
└── LICENSE
```

## 問い合わせ

本リポジトリに関する質問・不具合の報告・要望は、[GitHubのIssues](https://github.com/riken-grp/guardian_robot_system/issues)に投稿してください。  
