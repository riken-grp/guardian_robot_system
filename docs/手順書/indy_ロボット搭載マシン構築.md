# ロボット搭載マシン構築手順

> **注意**  
> ロボット搭載マシンは、サーバマシン上のMongoDBに接続して動作する。  
> 本手順の前に、[サーバマシン構築.md](サーバマシン構築.md)の「5. MongoDBの構築」を実施し、MongoDBを構築しておくこと。  
> 「5. 環境変数設定」で設定する`MONGO_URI`、`MONGO_PORT`には、構築したMongoDBの値を使用する。

本手順は、0章のネットワーク接続のあと、1章の**一括インストール(自動)**と、2〜8章の**手動設定**を順に行う。  
1章の一括インストールを実行したあと、**2章以降の手動設定を必ず実施すること**。  
一括インストールで実行される内容(手動でインストールする場合の手順)は、末尾の「A. 一括インストールの内容」にまとめている。

|章|内容|実施方法|
|---|---|---|
|0. ロボットへのアクセス|ネットワーク(Wi-Fi)の接続|手動|
|1. 一括インストール|パッケージ・ライブラリのインストール|自動(`install_robot_packages.sh`)|
|2. 時刻同期設定(chrony)|同期先(サーバマシン)の設定|手動|
|3. Avahi設定|ネットワークインタフェースの設定|手動|
|4. CANインターフェースの起動時自動設定|/etc/rc.local の作成|手動|
|5. 環境変数設定|`~/indy.env`、`~/.bashrc`|手動|
|6. ソフトウェアのビルド|colcon build|手動|
|7. 起動スクリプトの準備|シンボリックリンク、起動スクリプトの登録、動作確認|手動|
|8. 地図の作成|SLAM による地図の作成と配置|手動|
|A. 一括インストールの内容|1. で実行される内容(手動で行う場合の参考)|1. を実行した場合は不要|

## 0. ロボットへのアクセス(ネットワーク接続)

ロボット搭載マシンを操作するため、はじめにロボット搭載マシンをネットワーク(Wi-Fi)に接続する。  
接続方法は、次の①(ディスプレイをつないでGUIで設定)か②(有線LANでssh接続して設定)のどちらかとする。  
背面パネルの端子の位置は[Indyハードウェア仕様書.md](../仕様書/Indyハードウェア仕様書.md)の「2. 背面パネル」を参照。

### ① ディスプレイをつないでGUIで設定する

1. 背面パネルのUSB-C端子に、USB-Cケーブルでディスプレイを接続する。キーボードとマウスも接続する。  
   ※USB-C端子は差し込む向き(上下・裏表)があるため注意すること。
2. ロボットの電源を入れ、ログインする。
3. 画面右上のメニューから「設定」→「Wi-Fi」を開き、接続するネットワークを選んでパスワードを入力する。
4. 端末を開き、以下のコマンドで割り当てられたIPアドレスを確認する。
   ```
   hostname -I
   ```

### ② 有線LANでssh接続して設定する

1. 作業用PCと、背面パネルのLAN端子を、LANケーブルで接続する。
2. 作業用PCの有線LANのIPアドレスを、ロボット搭載マシンと同じネットワークに設定する(e.g. `192.168.5.20/24`)。  
   ※ロボット搭載マシンの有線LANのIPアドレスは、既定では`192.168.5.10/24`である。`192.168.5.10`以外のアドレスを使うこと。  
   ※作業用PCがUbuntuの場合の例(`<インタフェース名>`は`ip link`で確認する。このPCの再起動で消える一時的な設定である)。
   ```
   sudo ip addr add 192.168.5.20/24 dev <インタフェース名>
   ```
3. ロボットの電源を入れ、作業用PCから以下のコマンドでssh接続する。
   ```
   ssh <ユーザ名>@192.168.5.10
   ```
4. 以下のコマンドで、接続できるWi-Fiのネットワークを確認する。
   ```
   nmcli device wifi list
   ```
5. 以下のコマンドで、Wi-Fiに接続する。
   ```
   sudo nmcli device wifi connect "<SSID>" password "<パスワード>"
   ```
   ※接続の設定は保存され、次回の起動からは自動で接続される。
6. 以下のコマンドで、接続できたことと、割り当てられたIPアドレスを確認する。
   ```
   nmcli connection show --active
   hostname -I
   ```
7. (必要な場合)IPアドレスを固定する場合は、以下のコマンドを実行する(接続の名前は、手順6の`NAME`の値。通常はSSIDと同じ)。
   ```
   sudo nmcli connection modify "<接続の名前>" ipv4.method manual \
       ipv4.addresses <IPアドレス>/<プレフィックス長> ipv4.gateway <ゲートウェイ> ipv4.dns <DNSサーバ>
   sudo nmcli connection up "<接続の名前>"
   ```
   ※有線LANのssh接続のまま実行すれば、Wi-Fiの設定を変えても接続は切れない。
8. 作業用PCから、Wi-FiのIPアドレスでssh接続できることを確認する。
   ```
   ssh <ユーザ名>@<Wi-FiのIPアドレス>
   ```

以降の手順は、ロボット搭載マシンの端末(①)か、ssh接続した端末(②)で実施する。  
※確認したIPアドレスは、サーバマシンからロボット搭載マシンへの接続などで使用する。


## 1. 一括インストール

パッケージ・ライブラリのインストールは、`setup/robot/install_robot_packages.sh`で一括して実行する(実行される内容は「A. 一括インストールの内容」を参照)。

1. 以下のコマンドを実行し、guardian_robot_systemリポジトリをクローンして、一括インストールを実行する。
   ```
   sudo apt update
   sudo apt install -y git
   git clone <guardian_robot_systemリポジトリ> <guardian_robot_systemのパス>
   cd <guardian_robot_systemのパス>/setup/robot
   ./install_robot_packages.sh
   ```

   ※sudoできる一般ユーザで実行すること(rootでは実行しない)。  
   ※ROS2、zenohのaptリポジトリが既に設定されている場合(既にROS2が入っているマシンなど)は、鍵とリポジトリの設定を変更せずにそのまま使う。  
   ※一部の手順だけを実行する場合は、`./install_robot_packages.sh --help`で手順名を確認し、`./install_robot_packages.sh pyindy check`のように指定する。

2. 最後に「インストールが完了しました」と表示されることを確認する。  
   ※確認で問題が見つかった場合は`[WARN]`が表示される。表示に従って該当の手順を実行し直す。

3. 続けて、2〜8章の手動設定を順に実施する。

## 2. 時刻同期設定(chrony)

ロボット搭載マシンは、サーバマシンをNTPサーバとして時刻同期する(NTPクライアントとして設定する)。  
※先に[サーバマシン構築.md](サーバマシン構築.md)の「1. 時刻同期設定(NTPサーバ)」を実施しておくこと。

1. 以下のコマンドを実行し、設定ファイルのバックアップを作成する。
   ```
   sudo cp -p /etc/chrony/chrony.conf /etc/chrony/chrony.conf.old
   ```

2. /etc/chrony/chrony.confを開き、既存のpool行をコメントアウトして、以下のように同期先(サーバマシン)の設定を追加する。
   ```
   sudo vi /etc/chrony/chrony.conf
   ```

   ```
   #pool ntp.ubuntu.com        iburst maxsources 4
   #pool 0.ubuntu.pool.ntp.org iburst maxsources 1
   #pool 1.ubuntu.pool.ntp.org iburst maxsources 1
   #pool 2.ubuntu.pool.ntp.org iburst maxsources 2
   server 192.168.0.1 iburst
   ```

   ※`server`には、サーバマシンのIPアドレスを設定すること(`192.168.0.1`は例)。

3. 以下のコマンドを実行し、設定を反映して時刻同期状態を確認する。  
   `Reference ID`がサーバマシンのIPアドレスで、`Leap status`が`Normal`であれば正常。
   ```
   sudo systemctl restart chrony
   chronyc tracking
   ```

   ※restartの直後は同期前のため、`Reference ID`が`00000000 ()`、`Leap status`が`Not synchronised`と表示される。1分ほど待ってから、もう一度`chronyc tracking`を実行する。  
   　同期の状況は`chronyc sources -v`でも確認できる。サーバマシンの行の先頭が`^*`になれば同期している(`^?`は応答が無い状態)。

   ※数分待っても`Not synchronised`のままの場合は、以下を順に確認する。
   1. サーバマシンの/etc/chrony/chrony.confの`allow`に、ロボット搭載マシンのIPアドレスを含むネットワークが設定されているか([サーバマシン構築.md](サーバマシン構築.md)の「1. 時刻同期設定(NTPサーバ)」の手順3)。  
      例の`192.168.0.0/24`のままで、ロボット搭載マシンのIPアドレスが`192.168.1.x`などの別のネットワークの場合は同期できない。`allow`を変更した場合は、サーバマシンで`sudo systemctl restart chrony`を実行する。
   2. サーバマシン自身が同期しているか。サーバマシンで`chronyc tracking`を実行し、`Leap status`が`Normal`であることを確認する。  
      サーバマシンがインターネット上のNTPサーバに接続できない環境では、サーバマシンが同期できず、時刻を配信しない。この場合は、サーバマシンの/etc/chrony/chrony.confに`local stratum 10`を追加し、`sudo systemctl restart chrony`を実行する(サーバマシン自身の時計を基準に時刻を配信する設定)。
   3. ロボット搭載マシンからサーバマシンのUDP 123番ポートに届くか。サーバマシンでファイアウォール(ufw)を有効にしている場合は、`sudo ufw allow 123/udp`で許可する。

## 3. Avahi設定

Avahiにより、同じネットワーク内のマシンを`<ホスト名>.local`で名前解決できるようにする。  
設定するネットワークインタフェースはマシンごとに異なるため、マシンごとに確認して設定すること。

1. 以下のコマンドを実行し、他のマシンと通信するネットワークインタフェースの名前を確認する。  
   インタフェース名はマシンごとに異なる(e.g. `enp2s0`、`enp0s31f6`、無線LANの場合は`wlp3s0`など)。  
   他のマシンと同じネットワークのIPアドレスが割り当てられているものを選ぶ。
   ```
   ip -br addr
   ```

2. /etc/avahi/avahi-daemon.confを開き、以下の通り設定を編集する。  
   `allow-interfaces`には、手順1で確認したインタフェース名を設定する(`enp2s0`は例)。
   ```
   sudo vi /etc/avahi/avahi-daemon.conf
   ```

   ```
   use-ipv4=yes
   use-ipv6=no
   allow-interfaces=enp2s0
   ```  

3. 以下のコマンドを実行し、設定を反映させる。
   ```
   sudo service avahi-daemon restart
   ```

4. 他のマシンから以下のコマンドを実行し、本マシンのホスト名(`<ホスト名>.local`)でIPアドレスが引けることを確認する。
   ```
   avahi-resolve -n <本マシンのホスト名>.local
   ```

## 4. CANインターフェースの起動時自動設定

1. /etc/rc.localを作成し、以下の内容を記述する。
   ```
   sudo vi /etc/rc.local
   ```

   ```
   #!/bin/bash
   
   # CAN I/F setting
   slcand -o -c -f -s8 /dev/usbcan_rightarm rightarm
   ip link set rightarm up
   slcand -o -c -f -s8 /dev/usbcan_leftarm leftarm
   ip link set leftarm up
   slcand -o -c -f -s8 /dev/usbcan_neck neck
   ip link set neck up
   
   exit 0
   ```

2. 以下のコマンドを実行し、実行権限を付与する。
   ```
   sudo chmod +x /etc/rc.local
   ```

※アーム・首のモータのゼロ点設定やCAN IDの変更、LiDARのIPアドレス変更は、ハードウェア設定ツール([tools/other_tools/README.md](../../tools/other_tools/README.md))で行う。

## 5. 環境変数設定

ビルドや起動スクリプトは環境変数を参照するため、ビルドより先に本設定を行うこと。

1. 以下のコマンドを実行し、guardian_robot_system/indy.env.sampleをコピーして`~/indy.env`を作成する。
   ```
   cp <guardian_robot_systemのパス>/indy.env.sample ~/indy.env
   ```

2. `~/indy.env`を開き、以下の表に従ってロボット搭載マシン用に設定する。
   ```
   vi ~/indy.env
   ```

   表には、ロボット搭載マシンで値を設定する変数だけを載せている。  
   先頭に`#`が付いた行(`# export ...`)は、設定する場合だけ`#`を外して値を書く。設定しない場合は`#`を付けたままにする。

   |変数名|設定値|
   |---|---|
   |ON_ROBOT|`1`(ロボット搭載マシンでは必須)<br>※`1`以外の場合、ロボット専用パッケージ(arm_motor_control、rover_wrapper、microphone_arrayなど)がビルドされない。<br>また、zenoh-bridge-ros2ddsがサーバ側として起動してしまう。|
   |GUARDIAN_ROBOT_PATH|guardian_robot_systemリポジトリのパス|
   |ROBOT_NAME|ロボット名|
   |MONGO_URI|このロボットのMongoDB(ロボットDB)のホスト名またはIPアドレス(MongoDBを動かすサーバマシン)<br>※サーバマシンで`setup/mongo_docker/setup_mongo.sh`を実行したときの最後に表示される値にする。|
   |MONGO_PORT|ロボットDBのポート番号(e.g. 9110)<br>※同上。|
   |RISM_CONFIG_HOST<br>RISM_CONFIG_PORT<br>SCENARIO_DEMO|サーバマシンで`setup_mongo.sh`を実行したときの最後に表示された場合のみ、表示された`export`の行をそのまま`~/indy.env`の末尾に追記する。|
   |ROS_DOMAIN_ID|ROS_DOMAIN_ID(サーバマシンと同じ値を設定)|
   |ZENOH_PORT|zenohのポート番号(7447以外を使う場合のみ。サーバマシンと同じ値を設定)|
   |ZENOH_LISTEN|zenohで待ち受けるIPアドレス(待ち受けるネットワークを限定する場合のみ。未設定の場合は全インタフェース`0.0.0.0`)|
   |STATION_POSE|充電ステーションでドッキングしているときの位置と向き(`"x y yaw"`。x、yは地図の座標[m]、yawは向き[rad])<br>`20_set_poseangle_to_station.sh`はこの位置を初期位置に設定し、`40_goto_home.sh`、`40_goto_home_and_charge.sh`はこの位置から向きの方向へ0.5m進んだ位置(ホーム)へ移動する。<br>※「8. 地図の作成」の後に設定する。空の場合、これらのスクリプトはエラーで終了する。|
   |SLACK_WEBHOOK_URL|レスキューモードの通知先のSlack Webhook URL(通知する場合のみ。空の場合は通知しない)|
   |DEEPL_API_KEY|DeepLのAPIキー(chat_monitorで自動翻訳を使う場合のみ)|
   |MIC_ARRAY_DEVICE|マイクアレイのALSA入力デバイス名(`plughw:CARD=RASPZX16ch,DEV=0`以外の場合のみ)<br>※デバイス名は`arecord -L`で確認できる。|
   |SPEAKER_SINK|スピーカーのPulseAudioのsink名(音量の設定で使用。サンプルの値と異なるスピーカーを使う場合のみ)<br>※sink名は`pactl list short sinks`で確認できる。|
   |MIC_SOURCE|マイクのPulseAudioのsource名(`20_set_mic_volume_RASP-16ch.sh`で使用。サンプルの値と異なるマイクを使う場合のみ)<br>※source名は`pactl list short sources`で確認できる。|
   |AUDIO_SEND_DEVICE|サーバへ送る音声のPulseAudioの出力デバイス(sink)名(`10_indyXe_send_audio_server`を使い、既定の出力デバイス以外の音声を送る場合のみ)<br>※このsinkのモニター(`<sink名>.monitor`)を送る。sink名は`pactl list short sinks`で確認できる。|

   表に無い次の変数は、ロボット搭載マシンでは使用しないか、サンプルの値のまま使う。サンプルの記載から変更しないこと。  
   `RMW_IMPLEMENTATION`、`CYCLONEDDS_URI`、`ROS_LOG_DIR`、`ZENOH_MODE`、`ZENOH_ROBOT_ADDR`、`SCENARIO_ROBOTS`、`OPENAI_API_KEY`、`INDYXE_VIEWER_PORT`、`INDYXE_VIEWER_OPTS`、`ASR_GPU_ID`、`CUDA_VISIBLE_DEVICES`

   ※CycloneDDSは、リポジトリ内の`setup/ros2/zenoh/cyclonedds.xml`(通信をマシン内に限定する設定)を使用する。マシン間の通信はzenoh-bridge-ros2ddsが中継する。そのため、ホームディレクトリ等にcyclonedds.xmlを別途作成する必要はない。  
   ※`ZENOH_MODE`が空の場合、`ON_ROBOT`が`1`のため、zenoh-bridge-ros2ddsは待ち受け側(ロボット側)として起動する。  
   ※サンプルの「pyindy(サーバマシンのみ)」の設定は、`ON_ROBOT`が`1`の場合は何もしないため、残したままでよい。

3. .bashrcを開き、以下の設定を追加する。
   ```
   vi ~/.bashrc
   ```

   ```
   # ROS2
   
   source /opt/ros/humble/setup.bash
   source ~/indy.env
   if [ -f "$GUARDIAN_ROBOT_PATH/ros2_ws/install/local_setup.bash" ]; then
       source "$GUARDIAN_ROBOT_PATH/ros2_ws/install/local_setup.bash"
   fi
   
   . "$HOME/.cargo/env"
   ```

   ※ビルド結果(install/local_setup.bash)は「6. ソフトウェアのビルド」の後に読み込まれるようになる。

4. 以下のコマンドを実行して設定を反映し、環境変数が設定されていることを確認する。
   ```
   source ~/.bashrc
   echo $ON_ROBOT $GUARDIAN_ROBOT_PATH $ROBOT_NAME $ROS_DOMAIN_ID
   ```

   ※起動スクリプトは、tmuxが起動した時点の環境変数を引き継ぐ。後から`~/indy.env`を変更した場合は、`~/module_launch/kill_sessions.sh`で全セッションを停止して`tmux kill-server`を実行し、新しいターミナルから起動し直すこと。

## 6. ソフトウェアのビルド

1. 以下のコマンドを実行し、ビルドする。
   ```
   cd $GUARDIAN_ROBOT_PATH/ros2_ws
   colcon build
   ```

2. 以下のコマンドを実行し、ビルド結果を反映する。
   ```
   source ~/.bashrc
   ```

## 7. 起動スクリプトの準備

起動スクリプト(module_launch)と運用ツール(tools/bin)は、迷わず実行できるよう、ホームディレクトリにシンボリックリンクを作成して使用する。  
※コピーではなくシンボリックリンクを作成すること。各スクリプトはリポジトリ内の`enable`フォルダを参照するため、コピーした先の`enable`に登録したスクリプトは起動されない。

1. 以下のコマンドを実行し、ホームディレクトリにmodule_launch、bin、tmuxの設定ファイルへのシンボリックリンクを作成する。
   ```
   ln -s $GUARDIAN_ROBOT_PATH/modules/module_launch ~/
   ln -s $GUARDIAN_ROBOT_PATH/tools/bin ~/bin
   ln -s $GUARDIAN_ROBOT_PATH/modules/indy_modules/tmux/.tmux.conf ~/
   ```

   ※`~/bin`が既に存在する場合、2行目は`~/bin/bin`を作成してしまう。その場合は2行目の代わりに以下を実行し、個別にリンクを作成する。
   ```
   ln -s $GUARDIAN_ROBOT_PATH/tools/bin/* ~/bin/
   ```

2. 一度ログアウトし、再度ログインする。  
   `~/bin`はログイン時にPATHに追加される(Ubuntu標準の`~/.profile`の設定による)。  
   以下のコマンドを実行し、binのスクリプトが見つかることを確認する。
   ```
   which 00_module_launch.sh
   ```

3. 以下のコマンドを実行し、一括起動するスクリプトを`enable`フォルダに登録する(標準の組み合わせ)。  
   各スクリプトの概要は、[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)の「1. ソフトウェア構成」の「1.1. ロボット搭載マシン」を参照。
   ```
   cd ~/module_launch/enable
   ln -s ../available/000_zenoh_bridge.sh .
   ln -s ../available/00_charge_quiet.sh .
   ln -s ../available/00_indyXe_network_log.sh .
   ln -s ../available/01_indyXe_rover_sense.sh .
   ln -s ../available/02_indyXe_map.sh .
   ln -s ../available/02_indyXe_rover_base.sh .
   ln -s ../available/03_indyXe_slam_toolbox.sh .
   ln -s ../available/04_indyXe_robot_base.sh .
   ln -s ../available/05_indyXe_microphone_array.sh .
   ln -s ../available/05_indyXe_ssl_system.sh .
   ln -s ../available/10_indyXe_robot_sense.sh .
   ln -s ../available/20_grs_action_audio_play.sh .
   ln -s ../available/20_grs_action_eye.sh .
   ln -s ../available/20_grs_action_gesture.sh .
   ln -s ../available/20_grs_action_nav.sh .
   ln -s ../available/20_grs_action_ros_command.sh .
   ln -s ../available/20_grs_action_tts.sh .
   ln -s ../available/20_grs_action_volume.sh .
   ln -s ../available/20_grs_action_watchdog.sh .
   ln -s ../available/30_chat_monitor.sh .
   ls -l
   ```

   ※00_hv_watch(レスキューモード監視)は登録不要。`ON_ROBOT=1`の場合、module_launch.sh実行時に自動で起動される。  
   ※10_indyXe_mic2sock_16ch、10_indyXe_send_audio_serverは標準では登録しない。必要な場合のみ、上記と同様に登録する。  
   　ただし、10_indyXe_mic2sock_16chは05_indyXe_microphone_arrayと同時に起動できないため、10_indyXe_mic2sock_16chを登録する場合は05_indyXe_microphone_arrayと05_indyXe_ssl_systemの登録を外すこと(05_indyXe_ssl_systemは05_indyXe_microphone_arrayの音声を使う)。  
   ※05_indyXe_microphone_arrayは、ALSAの入力デバイス`plughw:CARD=RASPZX16ch,DEV=0`を使用する。異なる場合は`~/indy.env`の`MIC_ARRAY_DEVICE`で指定する。

4. ホームディレクトリで以下のコマンドを実行し、登録したスクリプトが一括起動されることを確認する。  
   起動・終了の詳細は、[Indyマニュアル.md](../マニュアル/Indyマニュアル.md)の「3. 起動手順」「5. 終了手順」を参照。
   ```
   cd ~
   module_launch/module_launch.sh
   module_launch/check_sessions.sh
   ```

   ※初めての環境で動かす場合は、既定の地図(GRPの環境用)では自己位置推定・ナビゲーションが正しく動かない。「8. 地図の作成」で地図を作成・配置すること。

5. ブラウザで`http://<ロボット搭載マシンのホスト名>:3000/`を開き、会話ログ(chat_monitor)が表示されることを確認する。  
   ※chat_monitorは、MongoDBの接続先として`~/indy.env`の`MONGO_URI`、`MONGO_PORT`を使用する。  
   ※ポート番号はchat_monitorの`config_server.js`の`display_port`で変更できる。

## 8. 地図の作成

自己位置推定(AMCL)とナビゲーションは、MongoDBの`map_server`パラメータで指定した地図を使用する。  
既定の地図(`grp_space.yaml`)はGRPの環境用のため、初めての環境で動かす場合は、SLAMで地図を作成し、worldパッケージに配置してから使用する。

### 8.1. SLAMの起動

1. 以下のコマンドを実行し、起動中のセッションをすべて停止する。  
   ※SLAM用のlaunchは、ローバのドライバ・LiDAR・rover_wrapperなども自分で起動する。通常の起動スクリプト(01_indyXe_rover_sense、02_indyXe_rover_baseなど)と同時に起動すると、ノードが重複して正しく動かない。  
   また、02_indyXe_mapが既存の地図を`/map`に配信するため、SLAMの地図と混ざる。
   ```
   ~/module_launch/kill_sessions.sh
   ~/module_launch/check_sessions.sh
   ```

2. (任意)別のマシンのrvizで地図を確認する場合は、以下のコマンドを実行し、zenoh-bridge-ros2ddsだけを起動する。
   ```
   ~/module_launch/available/000_zenoh_bridge.sh
   ```

3. ロボットを、地図の原点にしたい位置・向きに置く。  
   ※SLAMを開始した位置・向きが、地図の原点(x=0、y=0、yaw=0)になる。充電ステーションの前など、後で同じ位置に置き直しやすい場所を選ぶとよい。

4. 以下のコマンドを実行し、SLAM(slam_toolbox)を起動する。
   ```
   ros2 launch rover_tools slam_bringup.launch.py
   ```

   ※起動スクリプトの`03_indyXe_slam_toolbox`は、名前に反して地図を作成するものではない(作成済みの地図での自己位置推定とナビゲーションを起動する)。地図の作成には使用しないこと。

### 8.2. rvizでの地図の確認

1. 以下のコマンドを実行し、rvizを起動する。  
   ※ロボット搭載マシンにディスプレイがない場合は、別のマシンから起動する。別のマシンでは、[Indyマニュアル.md](../マニュアル/Indyマニュアル.md)の「8.1. マシン間のROS通信(zenoh)」の設定を行い、`export ROBOT_NAME=<ロボット名>`を設定してから`$GUARDIAN_ROBOT_PATH/tools/bin/60_rviz.sh`を実行する。
   ```
   60_rviz.sh
   ```

   ※60_rviz.shは、`modules/indy_modules/rviz2/robot_config.rviz`のロボット名を`ROBOT_NAME`に置き換えて起動する。Fixed Frameは`map`、Mapの表示は`/map`トピックに設定済みである。

2. 地図(Map)、LiDARの点群(LaserScan)、ロボットのモデル(RobotModel)が表示されることを確認する。  
   ※地図が表示されない場合は、別のターミナルで`ros2 topic list | grep map`を実行し、`/map`が配信されていることを確認する。

3. 「8.3. キーボードでの操作」でロボットを動かしながら、地図が広がっていくことを確認する。

### 8.3. キーボードでの操作

1. 別のターミナルで以下のコマンドを実行し、キーボード操作を起動する。  
   ※`/<ロボット名>/rover/cmd_vel`に速度指令を送る。速度はteleop_twist_keyboardの既定値(並進0.5m/s、回転1.0rad/s)で始まるため、地図の作成中は`z`キーで速度を下げてから動かすとよい。
   ```
   33_teleop_keyboard.sh
   ```

   ※「7. 起動スクリプトの準備」で`~/bin`に個別にリンクを作成した場合は、`ln -s $GUARDIAN_ROBOT_PATH/tools/bin/33_teleop_keyboard.sh ~/bin/`でリンクを追加する。

   |キー|動作|
   |---|---|
   |`i`|前進|
   |`,`|後退|
   |`j`|左回転|
   |`l`|右回転|
   |`u` / `o`|左前 / 右前に進む|
   |`k`(その他のキー)|停止|
   |`q` / `z`|速度を10%上げる / 下げる|
   |`Ctrl+C`|終了|

   ※キーを押したときだけ速度指令が送られる。ローバのドライバは、最後の速度指令から1.0秒を超えると停止するため、動かし続けるときはキーを押し続ける。  
   ※SLAMの起動中は、障害物回避(vel_filter)が動いていない。障害物や人にぶつからないよう、目で確認しながら操作すること。

2. 対象の環境全体を、ゆっくりと走行する。  
   ※急な回転は地図のずれの原因になるため、回転はゆっくり行う。  
   ※一周して開始位置付近に戻ると、ループの閉じ込みにより地図のずれが補正される。

### 8.4. 地図の保存

地図は、SLAMが動いている間に保存する。9.1でSLAMを起動したターミナルと、9.3のキーボード操作のターミナルは、`Ctrl+C`で終了せずにそのまま残しておく。

1. **新しいターミナルを開き**、以下のコマンドを実行して地図を保存する。  
   `<地図名>`には、環境を表す名前を付ける(e.g. `lab_1f`)。`<地図名>.pgm`(画像)と`<地図名>.yaml`(解像度・原点など)が作成される。
   ```
   mkdir -p ~/maps
   cd ~/maps
   ros2 run nav2_map_server map_saver_cli -f <地図名>
   ```

   ※`/map`トピックを受信して保存する。`Map saved successfully`と表示されれば成功。  
   ※`Failed to save the map`などで失敗した場合は、`ros2 topic list | grep map`で`/map`が配信されていることを確認し、もう一度実行する。

2. 以下のコマンドを実行し、保存した地図を確認する。  
   `image:`がパスを含まないファイル名(`<地図名>.pgm`)になっていること。パスが含まれている場合は、ファイル名だけに修正する。
   ```
   cat ~/maps/<地図名>.yaml
   ```

3. 地図を保存できたら、キーボード操作のターミナル(9.3)とSLAMのターミナル(9.1)で、それぞれ`Ctrl+C`を押して終了する。  
   ※地図の作成中、rover_wrapperが`~/config/rover_pose.txt`に新しい地図での現在位置を書き込んでいる。SLAMの終了後にロボットを動かさなければ、次の起動時にその位置から自己位置推定を始める。

### 8.5. 地図の配置

1. 以下のコマンドを実行し、保存した地図をworldパッケージの`map`フォルダにコピーする。
   ```
   cp ~/maps/<地図名>.pgm ~/maps/<地図名>.yaml $GUARDIAN_ROBOT_PATH/ros2_ws/indy/world/map/
   ```

2. 以下のコマンドを実行し、worldパッケージをビルドする。  
   ※地図はビルド時に`install/world/share/world/`へコピーされ、そこから読み込まれる。ビルドしないと新しい地図は使われない。
   ```
   cd $GUARDIAN_ROBOT_PATH/ros2_ws
   colcon build --packages-select world
   source ~/.bashrc
   ```

3. ロボットDBのMongoDB管理画面で、`robot_config`/`system_parameters`の`map_server`のDocumentを開き、以下の通り変更して保存する。  
   操作方法は、[Indyマニュアル.md](../マニュアル/Indyマニュアル.md)の「6.1. MongoDBでのパラメータ設定」を参照。

   |parameter名|設定値|
   |---|---|
   |map_yaml_file|`<地図名>.yaml`|
   |keepout_yaml_file|`""`(空)<br>※進入禁止エリアを設定する場合は、手順4で作成したファイル名にする。|

   ※既定の`keepout_yaml_file`(`grp_keepout.yaml`)はGRPの環境用で、大部分が進入禁止になっている。新しい地図で残したままにすると、ナビゲーションが動かなくなるため、必ず変更すること。  
   ※`keepout_yaml_file`が空の場合、進入禁止エリアの配信は起動しない。nav2のkeepoutフィルタは`Filter mask was not received`の警告を出すが、制限なしで動作する。

4. (任意)進入禁止エリアを設定する場合は、keepoutマップを作成する。
   1. `<地図名>.pgm`を画像編集ソフト(GIMPなど)で開き、ロボットが通ってよい場所を白、進入禁止の場所を黒で塗る。画像のサイズは変えないこと。
   2. `<地図名>_keepout.pgm`という名前でPGM形式(raw)で保存する。
   3. `<地図名>.yaml`をコピーして`<地図名>_keepout.yaml`を作成し、`image:`を`<地図名>_keepout.pgm`に変更する。`resolution`、`origin`は地図と同じ値のままにする。
   4. 2つのファイルを`world/map`に置き、手順2のビルドと、手順3の`keepout_yaml_file`の設定を行う。

   ※作成例は`world/map/grp_keepout.pgm`、`grp_keepout.yaml`を参照。

### 8.6. 新しい地図での動作確認

1. ロボットを、SLAMを終了した位置に置いたまま(または地図の原点に置き直して)、以下のコマンドを実行して起動する。
   ```
   cd ~
   module_launch/module_launch.sh
   module_launch/check_sessions.sh
   ```

   ※地図の原点に置き直した場合は、起動前に以下のコマンドを実行し、初期位置を原点にしておく。
   ```
   echo "0.0,0.0,0.0" > ~/config/rover_pose.txt
   ```

2. 以下のコマンドを実行してrvizを起動し、新しい地図が表示されることを確認する。
   ```
   60_rviz.sh
   ```

3. LiDARの点群(LaserScan)が地図の壁と重なっていない場合は、「2D Pose Estimate」で自己位置を設定する。
   1. rviz上部のツールバーで「2D Pose Estimate」を押下する。
   2. 地図上で、ロボットが実際にいる位置をクリックし、そのままロボットの向きの方向へドラッグして離す。
   3. LaserScanが地図の壁と重なることを確認する。ずれている場合は、もう一度設定する。

   ※設定した位置は`/<ロボット名>/rover/initialpose`に送られ、AMCLの自己位置が更新される(60_rviz.shの設定で変更済み)。

4. 「Goal Pose」で移動先を指定し、ナビゲーションで移動することを確認する。
   1. rviz上部のツールバーで「Goal Pose」を押下する。
   2. 地図上で、移動先の位置をクリックし、そのまま到着時に向かせたい方向へドラッグして離す。
   3. 経路(Path)が表示され、ロボットが移動先まで移動することを確認する。

   ※設定した移動先は`/<ロボット名>/rover/goal_pose`に送られる(60_rviz.shの設定で変更済み)。  
   ※rvizから送った移動先は、`40_stop_nav.py`(rover_wrapper経由の移動を止めるもの)では止まらない。途中で止める場合は、ロボットの現在位置付近をGoal Poseで指定し直す(新しい移動先で上書きされる)。

5. 新しい地図では座標が変わるため、地図の座標を使う設定(充電ステーションの位置、`~/indy.env`の`STATION_POSE`、シナリオで指定している移動先など)は、新しい地図の座標に合わせて変更すること。  
   ※Goal Poseで移動させた(または手で置いた)ロボットが目的の位置にある状態で`ros2 topic echo --once /<ロボット名>/rover/pose`を実行すると、その位置の座標を確認できる。  
   　`STATION_POSE`のyaw[rad]は、表示された`orientation`の`z`、`w`から`2*atan2(z, w)`で求める(e.g. `z: -0.707`、`w: 0.707`の場合は`-1.5708`)。


## A. 一括インストールの内容

「1. 一括インストール」で実行される内容である。**1. を実行した場合、本章の作業は不要。**  
スクリプトを使わずに手動でインストールする場合や、一部だけをインストールする場合(robodjなど)に参照する。  
※本章のコマンドの`$GUARDIAN_ROBOT_PATH`は、guardian_robot_systemのパスに読み替える(環境変数は「5. 環境変数設定」で設定するため、本章の時点では未設定)。

### A.1. 基本パッケージのインストール

1. 以下のコマンドを実行し、システムを最新の状態に更新する。
   ```
   sudo apt update
   sudo apt upgrade -y
   ```

2. 以下のコマンドを実行し、各種パッケージをインストールする。
   ```
   sudo apt install -y vim
   sudo apt install -y openssh-server 
   sudo apt install -y git
   sudo apt install -y net-tools
   sudo apt install -y tmux
   sudo apt install -y ffmpeg
   sudo apt install -y can-utils
   sudo apt install -y python3-pip python3-dev build-essential libasound2-dev
   ```

### A.2. ROS2のインストール

1. 以下のコマンドを実行し、ROS2リポジトリを追加する。
   ```
   sudo apt update && sudo apt install -y curl gnupg lsb-release
   sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg
   echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(source /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null
   ```

2. 以下のコマンドを実行し、ROS2をインストールする。
   ```
   sudo apt update
   sudo apt install -y ros-humble-desktop
   sudo apt install -y ros-dev-tools
   ```

3. 以下のコマンドを実行し、ROS2関連パッケージをインストールする。
   ```
   sudo apt install -y ros-humble-navigation2
   sudo apt install -y ros-humble-image-transport-plugins
   sudo apt install -y ros-humble-xacro
   sudo apt install -y ros-humble-image-proc
   sudo apt install -y ros-humble-rmw-cyclonedds-cpp
   sudo apt install -y ros-humble-urdf-launch
   sudo apt install -y ros-humble-pcl-ros
   sudo apt install -y ros-humble-moveit ros-humble-moveit-configs-utils ros-humble-moveit-kinematics ros-humble-moveit-simple-controller-manager
   sudo apt install -y ros-humble-diagnostic-updater
   sudo apt install -y ros-humble-laser-proc
   sudo apt install -y ros-humble-realsense2-camera
   sudo apt install -y ros-humble-slam-toolbox
   sudo apt install -y ros-humble-teleop-twist-keyboard
   ```

   ※MoveItは`ros-humble-moveit*`のようなワイルドカードで指定しないこと。不要なパッケージ(moveit_task_constructor、moveit_py、-dbgsymなど)まで入り、moveit_task_constructorとmoveit_pyのファイルが衝突してaptが壊れる。

4. 以下のコマンドを実行し、Pythonライブラリをインストールする。
   ```
   pip install "numpy==1.24.4" "opencv-python<4.12" open3d
   ```

   ※numpyは`1.24.4`、opencv-pythonは`4.12`未満を指定すること。

### A.3. zenoh-bridge-ros2ddsのインストール

ROSの通信はマシン内に限定しているため、サーバマシンなど別のマシンとのROS通信はzenoh-bridge-ros2ddsで中継する。  
別のマシン(rviz用のマシンなど)からROSトピックにアクセスする場合の設定は、[Indyマニュアル.md](../マニュアル/Indyマニュアル.md)の「8.1. マシン間のROS通信(zenoh)」を参照。

1. 以下のコマンドを実行し、zenohのaptリポジトリを追加する。
   ```
   sudo mkdir -p /etc/apt/keyrings
   curl -fsSL https://download.eclipse.org/zenoh/debian-repo/zenoh-public-key | sudo gpg --dearmor --yes --output /etc/apt/keyrings/zenoh-public-key.gpg
   echo "deb [signed-by=/etc/apt/keyrings/zenoh-public-key.gpg] https://download.eclipse.org/zenoh/debian-repo/ /" | sudo tee /etc/apt/sources.list.d/zenoh.list > /dev/null
   ```

2. 以下のコマンドを実行し、zenoh-bridge-ros2dds 1.9.0をインストールする。
   ```
   sudo apt update
   sudo apt install -y zenoh-bridge-ros2dds=1.9.0
   sudo apt-mark hold zenoh-bridge-ros2dds
   ```

   ※1.10.0以降はglibc 2.38以上(Ubuntu 24.04以降)が必要なため、Ubuntu 22.04ではインストールできない。  
   　`apt upgrade`で更新されないよう、`apt-mark hold`でバージョンを固定している。

3. 以下のコマンドを実行し、インストールされたことを確認する。
   ```
   zenoh-bridge-ros2dds --version
   ```

### A.4. chronyのインストール

同期先の設定は「2. 時刻同期設定(chrony)」で行う。

1. 以下のコマンドを実行し、chronyをインストールする。
   ```
   sudo apt install -y chrony
   sudo systemctl enable chrony
   ```

### A.5. mic2sock環境構築

1. 以下のコマンドを実行し、Rust環境を構築する。
   ```
   curl https://sh.rustup.rs -sSf | sh
   sudo apt install -y cargo
   ```

2. 以下のコマンドを実行し、JACK関連ライブラリをインストールする。
   ```
   sudo apt install -y jackd
   sudo apt install -y libjack-jackd2-dev
   ```

### A.6. Avahiのインストール

ネットワークインタフェースの設定は「3. Avahi設定」で行う。

1. 以下のコマンドを実行し、Avahiをインストールする。
   ```
   sudo apt install -y avahi-daemon
   sudo apt install -y avahi-utils
   ```

### A.7. pyindyのインストール

1. 以下のコマンドを実行し、pyindy(各モジュールが共通で使用するPythonライブラリ)をインストールする。
   ```
   cd <guardian_robot_systemのパス>/modules/pyindy
   pip3 install .
   ```

### A.8. chat_monitorの準備(Node.js)

会話ログ配信(chat_monitor)はNode.jsで動作する。chat_monitor(30_chat_monitor)は標準で起動する。

1. 以下のコマンドを実行し、Node.js(LTS版)をインストールする。
   ```
   sudo apt install -y nodejs npm
   sudo npm install -g n
   sudo n lts
   sudo apt purge -y nodejs npm
   exec $SHELL -l
   node --version
   ```

2. 以下のコマンドを実行し、chat_monitorが使用するライブラリをインストールする。
   ```
   cd $GUARDIAN_ROBOT_PATH/modules/indy_modules/chat_monitor
   npm install mongodb express deepl-node
   ```

### A.9. シナリオマネージャ(rism2)の準備(uv)

1. 以下のコマンドを実行し、シナリオマネージャ(rism2)を動かすためのuvと依存パッケージをインストールする。  
   ※シナリオマネージャは、ロボット搭載マシンで`~/module_launch/scenario_launch.sh`により起動し、ホスト上でuvを使って動作する(起動方法は[Indyマニュアル.md](../マニュアル/Indyマニュアル.md)の「3.4. シナリオの起動」を参照)。  
   ※rism2はPython 3.10で動作確認している(pyindyが`numpy==1.24.4`固定のため、Python 3.12ではビルドできない)。`.python-version`で3.10を指定しているため、Ubuntu 22.04のpython3(3.10)が使われる。python3が3.10以外の場合は、uvがPython 3.10を自動でダウンロードする。  
   ※依存パッケージ(pyindy経由のchromadb、onnxruntime、scipyなど)をダウンロードするため、インターネット接続と時間が必要。未実行の場合も、初回の`scenario_launch.sh`で自動でインストールされる。
   ```
   curl -LsSf https://astral.sh/uv/install.sh | sh
   ```

   新しいターミナルを開き、以下を実行する。
   ```
   uv --version
   cd $GUARDIAN_ROBOT_PATH/modules/scenario_manager/rism2
   uv sync
   ```

   ※シナリオマネージャは、サーバマシンの設定DB(既定のポート9100)とロボットDB(e.g. 9110)に接続する。ロボット搭載マシンから両方のポートに到達できること。
