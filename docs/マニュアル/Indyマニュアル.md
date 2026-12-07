# Indyマニュアル

## 1. 概要

本リポジトリでは、以下の2つのロボットシステムを動かすことができる。

|システム|概要|使用するマシン|
|---|---|---|
|Indy|自律対話ロボット|① ロボット搭載マシン、② サーバマシン|
|robodj|2台のロボット(dj_ri、dj_ken)による会話システム。本リポジトリの機能を使った、Indyとは別のロボットシステム|③ robodj、② サーバマシン(MongoDB・時刻同期のみ)|

Indyを動かすには、① ロボット搭載マシンと② サーバマシンの両方を構築する必要がある(③ robodjは不要)。  
robodjを動かす場合は、③ robodjを構築し、MongoDBを② サーバマシン上に構築する。

各マシンで動作するソフトウェアの構成(起動スクリプトの一覧)、マシン間の通信、MongoDBのデータ構成は、[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)を参照すること。  
ロボット本体の機器構成は、[Indyハードウェア仕様書.md](../仕様書/Indyハードウェア仕様書.md)を参照すること。

## 2. 起動手順

### 2.1. マシンの構築

使用するマシンを構築する。  
Indyを動かす場合はロボット搭載マシンとサーバマシン、robodjを動かす場合はrobodjとサーバマシンを構築する。  
それぞれ以下の手順書を参照すること。

※ロボット搭載マシン、robodjはサーバマシン上のMongoDBに接続する。  
　先にサーバマシンを構築し、MongoDBを構築しておくこと(サーバマシン構築.mdの「5. MongoDBの構築」)。  
　MongoDBは、対話式のツール`setup/mongo_docker/setup_mongo.sh`で構築する。  
　MongoDBは2種類あり、全ロボット共通の設定DB(既定のポート9100)と、ロボットごとのロボットDB(ロボットN台目は9100+10×N。1台目は9110)を使う。  
　設定DBとロボットDBの中身は、[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)の「3. MongoDBのデータ構成」を参照すること。

- サーバマシン(Indy・robodj共通。MongoDBの構築を含む)
  - [docs/手順書/サーバマシン構築.md](../手順書/サーバマシン構築.md)
- ロボット搭載マシン(Indy)
  - [docs/手順書/indy_ロボット搭載マシン構築.md](../手順書/indy_ロボット搭載マシン構築.md)
- robodj(robodjを使う場合のみ)
  - [docs/手順書/robodj構築.md](../手順書/robodj構築.md)
- Windowsマシン(AudioTrackerなどWindows側の音声認識関連機能を使う場合のみ)
  - 以下のコマンドで、Windows用のリポジトリ(indy-win。オーディオトラッカー、mic2sockの受信側(shim)、時刻同期ツールなどの実行ファイル一式)をクローンする。  
    セットアップ(`indy`フォルダを`C:/`にコピーし、各設定ファイルにIPアドレス・ポートを設定する)は、indy-winのREADMEを参照すること。
    ```
    git clone https://github.com/sigroup-official/indy-win.git
    ```
  - ※Windowsマシンを使うのは、ロボット搭載マシンで`10_indyXe_mic2sock_16ch`(mic2sock)を使う構成の場合である。既定のマイクアレイ(`05_indyXe_microphone_array`)を使う構成では不要。

### 2.2. 起動スクリプトの配置

起動スクリプト(module_launch)と運用ツール(tools/bin)は、ホームディレクトリに作成したシンボリックリンクから使用する。  
どのマシンでも、ホームディレクトリで`module_launch/module_launch.sh`のように起動できる。  
配置手順は、各マシンの構築手順書の「起動スクリプトの準備」を参照すること。

- ロボット搭載マシン: [indy_ロボット搭載マシン構築.md](../手順書/indy_ロボット搭載マシン構築.md)の「8. 起動スクリプトの準備」
- サーバマシン: [サーバマシン構築.md](../手順書/サーバマシン構築.md)の「9. 起動スクリプトの準備」
- robodj: [robodj構築.md](../手順書/robodj構築.md)の「7. 起動スクリプトの準備」

tmuxが起動している状態でtmuxの設定を変更した場合は、以下のコマンドを実行して反映させる。
```
tmux source ~/.tmux.conf
```

### 2.3. ロボットの電源を入れる

電源ボタンと非常停止ボタンは、ロボットの背面パネルにある(位置は[Indyハードウェア仕様書.md](../仕様書/Indyハードウェア仕様書.md)の「背面パネル」を参照)。

1. ロボットが充電されていることを確認する。  
   充電ステーションでロボットごと充電する(「3.3. ロボットを充電する」参照)。

2. 非常停止ボタンが解放されていることを確認する。

3. 電源ボタンを押下し、ロボットの電源を入れる。  
   ボタンが緑色に点灯すれば、起動完了。  
   <img src="image/power_on.png" width="150" height="150" />

### 2.4. ソフトウェアの起動

それぞれの環境ごとにIndyの起動方法を示す。  
サーバマシンの場合も、起動スクリプトはホスト上(コンテナ外)で実行する。  

① 機能の一括起動方法  
② 機能の個別起動方法  
③ WindowsマシンでのAudioTracker関連機能の起動方法

#### ① 機能の一括起動方法

1. 機能を起動したいユーザ/マシンにssh接続する。
   ```
   ssh <ユーザ名>@<マシン名>
   ```

2. modules/module_launch/availableに格納されているスクリプト群から、  
   一括起動したいスクリプトのシンボリックリンクをenableフォルダに作成する。  
   ※標準の組み合わせは、各マシンの構築手順書の「起動スクリプトの準備」で登録済みである。追加・変更する場合のみ実施する。
   ```
   cd ~/module_launch/enable
   ln -s ../available/<スクリプト名> .
   ```

3. module_launch.shを実行する。
   ```
   ~/module_launch/module_launch.sh
   ```

#### ② 機能の個別起動方法

1. 機能を起動したいユーザ/マシンにssh接続する。
   ```
   ssh <ユーザ名>@<マシン名>
   ```

2. check_sessions.shで起動したい機能が既に起動していないか確認する。  
   二重起動を防ぐため、起動していた場合は停止する。
   ```
   ~/module_launch/check_sessions.sh

   # 起動していた場合は停止
   tmux send-keys -t <セッション名> C-c
   ```

3. 起動したいスクリプトを実行する。  
   MongoDBの接続先は以下のいずれかの方法で指定することができる。
   ```
   # 環境変数を使用する場合、引数不要
   ~/module_launch/enable(or available)/--.sh
 
   # 引数で設定する場合
   ~/module_launch/enable(or available)/--.sh <MONGO_URI> <MONGO_PORT>
   ```

#### ③ WindowsマシンでのAudioTracker関連機能の起動方法

Windowsマシンで、`C:/indy/audiotracker-launch.bat`を実行する(バッチ内のすべてのモジュールが起動する)。  
正しく動作しているかの確認方法と、うまく動かない場合の対処は、indy-win(「2.1. マシンの構築」参照)のREADMEを参照すること。

### 2.5. シナリオの起動

シナリオは、シナリオマネージャ(`modules/scenario_manager/rism2`)が実行する。  
シナリオマネージャは設定DBの`rism_configs`を読み、そこに書かれたロボットDBからシナリオを読む(「5.2. 新規シナリオの追加」参照)。  
起動には`uv`が必要である(初回の起動時に依存パッケージが自動でインストールされる)。

1. シナリオ起動マシン(通常はロボット搭載マシン。robodjの場合はrobodj)にて、以下のコマンドを実行する。
   ```
   ~/module_launch/scenario_launch.sh
   ```
   tmuxセッション`scenario_manager`で、以下のコマンドが実行される。
   ```
   cd $GUARDIAN_ROBOT_PATH/modules/scenario_manager/rism2
   uv run main.py --robots $SCENARIO_ROBOTS --demo $SCENARIO_DEMO --host $RISM_CONFIG_HOST --port $RISM_CONFIG_PORT
   ```

   使用する環境変数(~/indy.envで設定する)を以下に示す。

   |環境変数|内容|未設定の場合|
   |---|---|---|
   |`GUARDIAN_ROBOT_PATH`|リポジトリのパス|起動しない(必須)|
   |`SCENARIO_ROBOTS`|シナリオの対象ロボット(設定DBの`robot_list`の`robot_id`)。空白区切りで複数指定可|`ROBOT_NAME`|
   |`SCENARIO_DEMO`|デモID(設定DBの`demo_list`の`demo_id`)|`<SCENARIO_ROBOTSの先頭のロボット名>_demo`|
   |`RISM_CONFIG_HOST`|設定DBのホスト名|`MONGO_URI`|
   |`RISM_CONFIG_PORT`|設定DBのポート番号|`9100`|

   ※`MONGO_PORT`(ロボットDBのポート番号)は使用しない。ロボットDBの場所は、設定DBの`robot_list`、`demo_list`に書かれている。  
   ※`RISM_CONFIG_HOST`、`RISM_CONFIG_PORT`は、設定DBをロボットDBと別のサーバ、または9100以外のポートに置いた場合のみ設定する。  
   　`SCENARIO_DEMO`は、デモIDを既定と異なる値にした場合のみ設定する。  
   　設定すべき値は、MongoDBの構築時に`setup_mongo.sh`が最後に表示する。

   robodjのように1台のマシンで複数のロボットのシナリオを実行する場合は、~/indy.envに以下を設定する。  
   シナリオの`actor`の`robot1`、`robot2`、…は、`SCENARIO_ROBOTS`に指定した順にロボットに対応する。  
   デモIDの既定は先頭のロボット名から決まる(下記の場合は`dj_ri_demo`)ため、異なる場合は`SCENARIO_DEMO`も設定する。
   ```
   export SCENARIO_ROBOTS="dj_ri dj_ken"
   ```

シナリオの停止は、「3.1. ソフトウェアの終了」を参照すること(セッション名は`scenario_manager`)。

## 3. 終了手順

### 3.1. ソフトウェアの終了

それぞれの環境ごとにIndyの終了方法を示す。  

① 機能の一括終了方法  
② 機能の個別終了方法  
③ WindowsマシンでのAudioTracker関連機能の終了方法

#### ① 機能の一括終了方法
1. 停止したいマシンにて、以下のコマンドを実行する。  
   `enable`に登録した各セッションと、シナリオ(scenario_manager)が停止する。
   ```
   ~/module_launch/kill_sessions.sh
   ```

#### ② 機能の個別終了方法
1. check_sessions.shで起動中のセッションを確認し、終了したいセッションを停止する。
   ```
   ~/module_launch/check_sessions.sh

   # 終了したいセッションを停止
   tmux send-keys -t <セッション名> C-c
   ```

#### ③ WindowsマシンでのAudioTracker関連機能の終了方法

Windowsマシンで、`audiotracker-launch.bat`で起動したモジュール(array-receiver、soundloc、audio tracker GUI)のウィンドウをすべて閉じる。

### 3.2. ロボットの電源を切る

1. 電源ボタンを押下し、ロボットの電源を切る。  
   電源ボタンが消灯すれば、シャットダウン完了。  
   <img src="image/power_off.png" width="150" height="150" />

### 3.3. ロボットを充電する

充電ステーションへの自動ドッキングで充電する場合は、「4.2. ⑨ 充電開始指令」を参照すること。  
手動で充電する場合は、以下の手順で行う。充電口・充電器の写真は[Indyハードウェア仕様書.md](../仕様書/Indyハードウェア仕様書.md)の「充電」を参照すること。

1. Indy背面(ローバ部)の充電口に、充電ステーションの充電器を差し込む。

2. 充電器本体のランプで、充電の状態を確認する。
   - オレンジ色に点滅：充電中
   - 緑色に点滅：100%近くまで充電されたため、充電停止

## 4. 操作方法

### 4.1. マシン間のROS通信(zenoh)

> **注意**  
> ROSの通信は、各マシン内に限定する設定にしている(~/indy.envの`CYCLONEDDS_URI`で読み込むcyclonedds.xml)。  
> そのため、**別のマシンからROSトピックにアクセスする場合は、zenoh-bridge-ros2ddsの設定が必須**である。  
> 設定していないマシンからは、`ros2 topic list`などを実行してもトピックが見えず、操作コマンドも届かない。

- ロボット搭載マシン、robodjは待ち受け側、サーバマシンは接続側として、起動スクリプト`000_zenoh_bridge`で起動する(各マシンの構築手順書参照)。
- rviz用のマシンなど、他のマシンをつなぐ場合は、そのマシンで以下を行う。
  1. Ubuntu 22.04、ROS 2 humbleをインストールし、guardian_robot_systemリポジトリをクローンする。
  2. [indy_ロボット搭載マシン構築.md](../手順書/indy_ロボット搭載マシン構築.md)の「2.3. zenoh-bridge-ros2ddsのインストール」を実施する。
  3. 以下の環境変数を設定する(`ROS_DOMAIN_ID`は接続先と同じ値)。
     ```
     export GUARDIAN_ROBOT_PATH=<guardian_robot_systemのパス>
     export ROS_DOMAIN_ID=<接続先と同じROS_DOMAIN_ID>
     export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
     export CYCLONEDDS_URI=file://$GUARDIAN_ROBOT_PATH/setup/ros2/zenoh/cyclonedds.xml
     ```
  4. 以下のコマンドを実行し、接続先(ロボット搭載マシンまたはrobodj)のブリッジに接続する。  
     ※ポート番号は、接続先の`ZENOH_PORT`(未設定の場合は7447)に合わせる。
     ```
     ROS_DISTRO=humble zenoh-bridge-ros2dds -c $GUARDIAN_ROBOT_PATH/setup/ros2/zenoh/bridge_server.json5 -d $ROS_DOMAIN_ID -e tcp/<接続先のIPアドレス>:7447
     ```
  5. 別のターミナルで`ros2 topic list`を実行し、接続先のトピックが見えることを確認する。

  ※サーバマシンと他のマシンが、同時に1台のロボットへ接続する構成は動作未確認。

### 4.2. 主なROSトピックによる操作方法

以下のコマンドは、ロボット搭載マシン上、またはzenohでロボット搭載マシンに接続したマシン上で実行する(「4.1. マシン間のROS通信(zenoh)」参照)。

#### ① キーボードによるローバ操作

以下のコマンドを実行すると、キーボードによるローバ操作が可能となる。  
速度指令は`/<ロボット名>/rover/cmd_vel`に送られる(ロボット名は~/indy.envの`ROBOT_NAME`を使用)。
```
33_teleop_keyboard.sh
```

※`33_teleop_keyboard.sh`はtools/binにあり、「2.2. 起動スクリプトの配置」で作成した~/binのリンクから実行する。~/binに個別にリンクを作成した場合は、`ln -s $GUARDIAN_ROBOT_PATH/tools/bin/33_teleop_keyboard.sh ~/bin/`でリンクを追加する。  
※`ROBOT_NAME`が未設定の場合、または`teleop_twist_keyboard`がインストールされていない場合は、エラーを表示して終了する。  
※スクリプトを使わない場合は、以下のコマンドで同じ操作ができる。
```
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args -r cmd_vel:=/<ロボット名>/rover/cmd_vel
```

- 操作方法
  - iキー: 前進
  - kキー: 停止
  - ,キー: 後退
  - jキー: 左回転
  - lキー: 右回転
  - qキー: ロボット速度上昇
  - zキー: ロボット速度減少

#### ② 直進(後退)指令

以下のコマンドを実行すると、指定した距離だけ直進(後退)する。
```
ros2 topic pub /<ロボット名>/rover/move_straight std_msgs/msg/Float32 "data: <距離>" -1
```

- 距離  
  メートル単位で設定する(e.g. 1.0、-5.0)。  
  正の値で直進、負の値で後退する。

#### ③ 回転指令

以下のコマンドを実行すると、指定した角度だけ回転する。
```
ros2 topic pub /<ロボット名>/rover/rotate std_msgs/msg/Float32 "data: <角度>" -1
```

- 角度  
  ラジアン単位で設定する(e.g. 1.0、-2.0)。  
  正の値で反時計周りに、負の値で時計回りに回転する。

#### ④ ナビゲーション指令

以下のコマンドを実行すると、指定した位置に移動する。
```
ros2 topic pub /<ロボット名>/rover/navigate common_msgs/msg/PoseAngle "header:
  stamp:
    sec: 0
    nanosec: 0
  frame_id: ''
position:
  x: <x座標>
  y: <y座標>
  z: 0.0
angle: <向き>" -1
```

- x座標・y座標  
  メートル単位で、原点からの絶対位置を設定する(e.g. 1.0、-5.0)。
- 向き  
  ラジアン単位で、原点からの絶対角度を設定する(e.g. 1.0、-2.0)。
     
#### ⑤ 現在位置設定指令

以下のコマンドを実行すると、現在位置の設定を行う。  
現在の位置がずれていた場合に使用する。
```
ros2 topic pub /<ロボット名>/rover/set_initialpose common_msgs/msg/PoseAngle "header:
  stamp:
    sec: 0
    nanosec: 0
  frame_id: ''
position:
  x: <x座標>
  y: <y座標>
  z: 0.0
angle: <向き>" -1
```

- x座標・y座標  
  メートル単位で、原点からの絶対位置を設定する(e.g. 1.0、-5.0)。
- 向き  
  ラジアン単位で、原点からの絶対角度を設定する(e.g. 1.0、-2.0)。

#### ⑥ 停止指令

ローバ移動中に以下のコマンドを実行すると、ローバを停止する。
```
ros2 topic pub /<ロボット名>/rover/stop std_msgs/msg/Empty "{}" -1
```

#### ⑦ 腕の角度変更指令

以下のコマンドを実行すると、関節数分の腕のモータを指定した角度にまとめて変更する。
```
# 腕の全モータ有効化
ros2 topic pub /<ロボット名>/<アーム名>/enable std_msgs/msg/Empty "{}" -1

# 腕の角度変更
ros2 topic pub /<ロボット名>/<アーム名>/goal_joints sensor_msgs/msg/JointState "header:
  stamp:
    sec: 0
    nanosec: 0
  frame_id: ''
name: []
position: [<第1ジョイント位置>, <第2ジョイント位置>, <第3ジョイント位置>, <第4ジョイント位置>]
velocity: []
effort: []" -1
```

- アーム名  
  `right_arm`と`left_arm`のどちらかを設定する。

- 各ジョイント位置  
  - `arm_motor_control/config/arm_motor_control.yaml`の`max_position`と`min_position`の範囲内で、ラジアン単位で設定する。
  - **`name` フィールドは使用されない。**  
    受信側は `position` のみを参照するため、値は`arm_motor_control.yaml`の`joint_names`パラメータの並び順（bracket_arm_a → b → c → d）で指定すること。  
    順序を誤ると意図しない関節が動作する。

#### ⑧ 首、腰の角度変更指令

以下のコマンドを実行すると、首、腰のモータを指定した角度に変更する。
```
ros2 topic pub /<ロボット名>/motor_control/control_position sensor_msgs/msg/JointState "header:
  stamp:
    sec: 0
    nanosec: 0
  frame_id: ''
name: ["<ロボット名>_neck_yaw_joint", "<ロボット名>_neck_pitch_joint", "<ロボット名>_body_pitch_joint"]
position: [<首のジョイント位置(yaw)>, <首のジョイント位置(pitch)>, <腰のジョイント位置(pitch)>]
velocity: []
effort: []" -1
```

- 各ジョイント位置  
  - `motor_driver/motor_control/config/motor_control.yaml`の`max_position`と`min_position`の範囲内で、ラジアン単位で設定する。

#### ⑨ 充電開始指令

以下のコマンドを実行すると、ロボットの背後3m x 3mの空間内の充電ステーションを探し、自動ドッキングを行う。
```
ros2 topic pub /<ロボット名>/auto_charge/dock_start std_msgs/msg/Empty "{}" -1
```

### 4.3. rvizによる操作

rvizの地図上で、ロボットの現在位置の設定(「4.2. ⑤ 現在位置設定指令」と同じ)と、移動先の指定(「4.2. ④ ナビゲーション指令」と同じ)ができる。  
ロボット搭載マシンで、地図・自己位置推定・ナビゲーション(`02_indyXe_map`、`02_indyXe_rover_base`など)が起動していること。

1. 以下のコマンドを実行し、rvizを起動する。  
   ※別のマシンから起動する場合は、「4.1. マシン間のROS通信(zenoh)」の設定を行い、`export ROBOT_NAME=<ロボット名>`を設定してから`$GUARDIAN_ROBOT_PATH/tools/bin/60_rviz.sh`を実行する。
   ```
   60_rviz.sh
   ```
   画面上部のツールバーに、①「2D Pose Estimate」と②「2D Goal Pose」のボタンがある。  
   <img src="image/rviz_pose_tools.png" width="710" />

2. **現在位置の設定(①2D Pose Estimate)**  
   地図上のロボットの位置が実際とずれている場合に行う。
   1. ツールバーの「2D Pose Estimate」をクリックする。
   2. 地図上で、ロボットが実際にいる位置をクリックし、そのままロボットの正面の向きへドラッグして離す。  
      `/<ロボット名>/rover/initialpose`に送られ、ロボットの位置と向きが設定される。
   3. LiDARの点群(LaserScan)が、地図の壁と重なっていることを確認する。ずれている場合は、もう一度行う。

3. **移動先の指定(②2D Goal Pose)**
   1. ツールバーの「2D Goal Pose」をクリックする。
   2. 地図上で、移動先の位置をクリックし、そのまま到着時に向かせたい方向へドラッグして離す。  
      `/<ロボット名>/rover/goal_pose`に送られ、ロボットが移動を始める。
   3. 移動を途中で止める場合は、「2D Goal Pose」でロボットの現在の位置を移動先に指定し直す。危険な場合は、非常停止ボタンを押す(「6.1. 非常停止」参照)。  
      ※「4.2. ⑥ 停止指令」では、rvizから指定した移動は止まらない。

※ボタンを押すとロボットが動くため、ロボットの周囲の安全を確認してから行うこと。  

## 5. 設定の変更

### 5.1. MongoDBでのパラメータ設定

各Documentとそれを読み込むモジュールの対応は、[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)の「3.1. パラメータ」を参照すること。  
各モジュールは起動時にパラメータを読み込むため、変更後は対象モジュールを再起動すること(「6.3. 機能の個別再起動」参照)。

MongoDBは、設定DBとロボットDBの2種類がある。主なパラメータの置き場所を以下に示す。  
詳細は、[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)の「3. MongoDBのデータ構成」を参照すること。

|MongoDB|既定のポート|主なDatabase/Collection|内容|
|---|---|---|---|
|設定DB(全ロボット共通)|9100|`rism_configs`/`rism_config`|シナリオマネージャの設定|
|||`rism_configs`/`robot_list`|ロボットごとの設定(接続するDB、LLMのプロンプト、音声認識の設定など)|
|||`rism_configs`/`demo_list`|デモごとの設定(シナリオを読むDB)|
|||`rism_configs`/`common`|全ロボット共通の設定(天気の取得など)|
|ロボットDB(ロボットごと)|9100+10×N(1台目は9110)|`robot_config`/`system_parameters`|各モジュールのパラメータ(「3.1. パラメータ」)、LLMの接続先と切り替え(`name`が`llm`のDocument)|
|||`demo_configs`/`scenarios`など|シナリオ(「5.2. 新規シナリオの追加」)|
|||`memory_settings`、`persona`|LLMのプロンプト、ジェスチャーの定義など|
|||`tBlackBoard`|観測、ロボットへの動作指示、実行中の状態など(ロボット・シナリオマネージャが書き込む)|

1. ブラウザでMongoDB管理画面(Web UI)に接続する。  
   URLは`http://<MongoDBサーバのホスト名>:<MongoDBのポート番号+1>/`である(e.g. 設定DBは9101、1台目のロボットDBは9111)。  
   Web UIの種類(mongo-express、DbGate、なし)は、MongoDBの構築時に`setup_mongo.sh`で選択する。  
   ※mongo-expressは、MongoDBごとに1つ起動する(各MongoDBのポート番号+1)。  
   ※DbGateは、composeファイルごとに1つ起動し、その中のすべてのMongoDBを扱う(設定DBとロボットDBを同じサーバに置いた場合は、設定DBのポート番号+1)。  
   ※Web UIはログインなしで、同じネットワーク内の他のマシンから開ける。信頼できるネットワーク内でのみ使用すること。  
   以降の手順は、mongo-expressの画面での操作を示す。

2. ロボットDBのWeb UIで、Databasesの中から、「robot_config」を押下する。

3. Collectionsの中から、「system_parameters」を押下する。

4. 変更したいモジュールのDocument(`name`の値で判別する。[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)の「3.1. パラメータ」参照)を押下する。

5. Document編集画面にて、対象のパラメータを変更する。

6. 「Save」ボタンを押下する。

### 5.2. 新規シナリオの追加

シナリオは、ロボットDBの`demo_configs`に置く。  
どのDBのシナリオを使うかは、設定DBの`rism_configs`/`demo_list`のデモ(`SCENARIO_DEMO`で指定したデモID)に書かれている(既定ではロボットDBの`demo_configs`)。  
シナリオの書き方の詳細(全フィールド、条件の書き方、イベントの種類、Event Generator)は、[modules/scenario_manager/rism2/docs/SCENARIO_SCHEMA.md](../../modules/scenario_manager/rism2/docs/SCENARIO_SCHEMA.md)を参照すること。  
サンプルは[modules/scenario_manager/rism2/samples/](../../modules/scenario_manager/rism2/samples/)にある(MongoDBの構築時にサンプルを入れることを選んだ場合は、ロボットDBに登録済みである)。

|Collection|内容|
|---|---|
|`scenarios`|メインシナリオ。`status`が`active`で`condition`に合うものから、`priority`を重みにして次に実行するものを選ぶ|
|`interruption_subscenarios`|割り込みサブシナリオ。`condition`に合う観測(音声認識、顔検出など)が来たら、実行中のシナリオに割り込んで実行する|
|`knowledge`|KnowledgeEventGeneratorが使う知識|

※シナリオ切り替え用のWeb UI(`modules/indy_modules/scenario_switchboard`)を使うと、ロボットDBの`demo_configs`/`scenarios`、`interruption_subscenarios`の`status`(`active`/`inactive`)を一覧から切り替えられる。起動方法は[README](../../modules/indy_modules/scenario_switchboard/README.md)を参照。

1. ブラウザでロボットDBのMongoDB管理画面(Web UI)に接続する(「5.1. MongoDBでのパラメータ設定」参照)。

2. Databasesの中から、「demo_configs」を押下する。

3. Collectionsの中から、「scenarios」、「interruption_subscenarios」のいずれかを押下する。

4. 画面左上の「New Document」ボタンを押下する。

5. Add Document画面で、シナリオを入力する。
   - scenariosの入力例(発話とジェスチャーの後、指定位置へ移動して発話する)
      ```
      {
        "name": "受付で案内",
        "status": "active",
        "version": "2.0",
        "priority": 100,
        "condition": {},
        "events": [
          {
            "actor": "robot1",
            "type": "action",
            "interruptable": false,
            "speak": {"type": "normal", "option": {"text": "受付へ移動します。"}},
            "gesture": {"type": "normal", "option": {"command": "raise_hand", "duration": 2}}
          },
          {
            "actor": "robot1",
            "type": "action",
            "interruptable": true,
            "navigation": {"type": "normal", "option": {"navigation": [1.0, -5.0, 1.57]}}
          },
          {
            "actor": "robot1",
            "type": "action",
            "interruptable": true,
            "speak": {"type": "normal", "option": {"text": "ご用の方は声をかけてください。"}}
          }
        ],
        "next_scenarios": []
      }
      ```

   - interruption_subscenariosの入力例(「こんにちは」「おはよう」と話しかけられたら返事をし、元のシナリオの続きに戻る)
      ```
      {
        "name": "あいさつへの返事",
        "status": "active",
        "version": "2.0",
        "priority": 100,
        "condition": {"asr": {"text": {"$regex": "こんにちは|おはよう"}}},
        "resume_after": "resume",
        "ignore_after_activated": 30,
        "ignore_same_observations": true,
        "events": [
          {
            "actor": "robot1",
            "type": "action",
            "interruptable": false,
            "speak": {"type": "normal", "option": {"text": "こんにちは！声をかけてくれてありがとうございます。"}},
            "gesture": {"type": "normal", "option": {"command": "bowing_max", "duration": 2}}
          }
        ]
      }
      ```

   - 主なフィールドの内容は、[Indyソフトウェア仕様書.md](../仕様書/Indyソフトウェア仕様書.md)の「3.2. シナリオ関連のコレクション」「3.3. eventsフィールド」を参照すること。
   - 座標(`navigation`)は、使用する地図に合わせて変更すること。`gesture`の`command`には、ロボットDBの`persona`/`ActionPrimitives`の`name`の値を記載する。
   - `next_scenarios`(次に実行するシナリオ)、`ignore_interruptions`(実行中は発動させないサブシナリオ)、`include`イベントの`scenario`には、参照先のシナリオの`_id`(24桁の16進数の文字列。e.g. `"6650a1b2c3d4e5f601234567"`)を記載する。  
     `_id`は、参照先のDocumentをWeb UIで開いて確認する。  
     ※サンプルのJSONにある`"@名前"`の形式は、サンプルの登録時にツールが`_id`に置き換えるためのもので、Web UIから直接登録する場合は使えない。

6. 「Save」ボタンを押下する。

追加・変更したシナリオは、シナリオマネージャを再起動しなくても反映される(メインシナリオは次のシナリオを選ぶときに読み込み、サブシナリオは変更を検知して読み直す)。  
シナリオの形がスキーマ(`modules/scenario_manager/rism2/src/rism2/schemas/scenario.schema.json`)に合わない場合は、シナリオマネージャのログに警告が出る(実行は止まらない)。  
不要になったシナリオは、Documentを削除するか、`status`を`inactive`にする(`inactive`のシナリオは自動では選ばれないが、`next_scenarios`、`include`からは実行できる)。

### 5.3. 地図・姿勢・目の画像の追加

Indyの動きは、地図、姿勢(ActionPrimitives)、目の画像を追加して増やせる。  
地図と目の画像は、追加したファイルがgitの管理対象にならない(`world/map`、`lcd_control/image`の`.gitignore`で、既定のファイル以外を除外している)。環境ごとのファイルは、既定のファイルとは別の名前で追加すること。

#### ① 地図

1. SLAMで地図を作成し、`ros2_ws/indy/world/map`に置いて、worldパッケージをビルドする。  
   手順は、[indy_ロボット搭載マシン構築.md](../手順書/indy_ロボット搭載マシン構築.md)の「9. 地図の作成」を参照すること(進入禁止エリア(keepoutマップ)の作成方法も記載している)。

2. ロボットDBの`robot_config`/`system_parameters`の`map_server`で、`map_yaml_file`(と、必要な場合は`keepout_yaml_file`)を新しい地図のファイル名に変更する(「5.1. MongoDBでのパラメータ設定」参照)。

3. 地図の座標を使う設定を、新しい地図の座標に合わせて変更する。
   - ロボット搭載マシンの~/indy.envの`STATION_POSE`(充電ステーションの位置)
   - シナリオの`navigation`の座標

#### ② 姿勢(ActionPrimitives)

シナリオの`gesture`で指定する姿勢は、ロボットDBの`persona`/`ActionPrimitives`に、1つの姿勢を1つのDocumentとして登録する。  
姿勢は動作のたびにMongoDBから読み込むため、追加・変更した姿勢は、再起動しなくても反映される。

1. 姿勢の角度を決める。  
   「4.2. 主なROSトピックによる操作方法」の「⑦ 腕の角度変更指令」「⑧ 首、腰の角度変更指令」で実際にロボットを動かし、角度を確かめる。  
   ※現在の角度は、`ros2 topic echo --once /<ロボット名>/right_arm/joints`(左腕は`left_arm`)で確認できる。

2. ロボットDBのWeb UIで、Databases「persona」→ Collections「ActionPrimitives」を開く。  
   似た姿勢のDocumentを開いて内容(`_id`を除く)をコピーし、「New Document」で新しいDocumentを作成して貼り付け、以下の形に書き換えて保存する。

   1つの姿勢(`simple`)の場合:
   ```
   {
       "name": "<姿勢名>",
       "option": {
           "type": "simple",
           "hold_time": 0.0,
           "head": [<首(yaw)>, <首(pitch)>],
           "body": [<腰(pitch)>],
           "rightArm": [<右腕 a>, <右腕 b>, <右腕 c>, <右腕 d>],
           "leftArm": [<左腕 a>, <左腕 b>, <左腕 c>, <左腕 d>]
       }
   }
   ```

   複数の姿勢を順に取る動き(`compound`)の場合:
   ```
   {
       "name": "<姿勢名>",
       "option": {
           "type": "compound",
           "hold_time": <各姿勢の間隔[秒]>,
           "simple_poses": ["<姿勢名1>", "<姿勢名2>", "<姿勢名1>"]
       }
   }
   ```

   |フィールド|内容|
   |---|---|
   |name|姿勢名。シナリオの`gesture`の`option.command`に書く名前。他の姿勢と重ならない名前にする。|
   |option.type|`simple`(1つの姿勢)、`compound`(`simple_poses`の姿勢を順に取る)|
   |option.head、body|首(yaw、pitch)、腰(pitch)の角度[rad]。範囲は「⑧ 首、腰の角度変更指令」を参照。|
   |option.rightArm、leftArm|腕の4つの関節の角度[rad]。順番(bracket_arm_a → b → c → d)と範囲は「⑦ 腕の角度変更指令」を参照。|
   |option.simple_poses|(`compound`のみ)順に取る姿勢の`name`のリスト。`simple`の姿勢を指定する。|
   |option.hold_time|(`compound`のみ)各姿勢を取ってから次の姿勢に移るまでの時間[秒]。`simple`では使用しない(0.0のままでよい)。|

3. シナリオの`gesture`で、`option.command`に姿勢名を書いて動作を確認する(「5.2. 新規シナリオの追加」参照)。

#### ③ 目の画像

1. 左目用と右目用の画像を用意する。
   - 240x240ピクセルのJPEG画像(`.jpg`)にする。
   - ファイル名は、左目を`L<名前>.jpg`、右目を`R<名前>.jpg`にする(e.g. `Lwink.jpg`、`Rwink.jpg`)。左右の画像は必ず両方用意する。

2. 2つの画像を`ros2_ws/indy/lcd_control/image`に置き、lcd_controlパッケージをビルドする。  
   ※画像はビルド時にインストール先(`install/lcd_control/share/lcd_control/image`)へコピーされ、そこから読み込まれる。ビルドしないと新しい画像は表示されない。
   ```
   cd $GUARDIAN_ROBOT_PATH/ros2_ws
   colcon build --packages-select lcd_control
   ```

3. シナリオの`eye`で、`image`に`L`、`R`を除いたファイル名を書く(e.g. `{"type": "normal", "image": "wink.jpg", "duration": 2}`)。  
   左右の目に、それぞれ`L<名前>.jpg`、`R<名前>.jpg`が表示される。画像は表示のたびに読み込むため、ビルド後は再起動しなくても使える。

## 6. トラブル時の対応

### 6.1. 非常停止

ロボットが危険な動きをしたときは、背面パネルの非常停止ボタンを押下する。  
次の機器への電源供給が遮断され、ローバ(移動)、腕、首・腰の動きが止まる(詳細は[Indyハードウェア仕様書.md](../仕様書/Indyハードウェア仕様書.md)の「背面パネル」を参照)。

- 首・腰のモータ
- 腕用モータ(左右各4つ)
- ローバ
- バンパセンサ

※**腕のモータの電源が切れるため、腕は重力で垂れ下がる。** 非常停止ボタンを押すときは、腕の下に人や物がないことに注意すること。  
※ロボット搭載マシン(PC)の電源は切れない。

非常停止から復帰するときは、以下の手順で行う。

1. ロボットの周囲の安全を確認し、非常停止ボタンを解放する。

2. ロボット搭載マシンで、ソフトウェアを再起動する。  
   非常停止の解除だけでは、ローバ・モータは動作を再開しない。
   ```
   ~/module_launch/kill_sessions.sh
   ~/module_launch/module_launch.sh
   ```
   ※ソフトウェアの終了・起動の詳細は「3.1. ソフトウェアの終了」「2.4. ソフトウェアの起動」を参照すること。

3. シナリオを使う場合は、「2.5. シナリオの起動」に従い、シナリオを起動し直す。

### 6.2. レスキューモード

ロボット搭載マシンでは、レスキューモード監視(00_hv_watch)が常駐し、以下のいずれかを検知するとレスキューモードに移行する。  
詳細は[modules/module_launch/rescue_mode/README.md](../../modules/module_launch/rescue_mode/README.md)を参照すること。

- MongoDBを動かすマシンへのpingが、3回連続で無応答または1000ms超となった
- 停止中のセッションが3つ以上になった(既定値)
- 直近3件のナビゲーションがすべて失敗した(既定値)

レスキューモードでの動作と、利用者が行うことを以下に示す。

1. **(ロボット)** Slackに`[<ロボット名>] レスキューモードに移行します。理由: <原因>`が通知される。
2. **(ロボット)** 各セッションが停止し、助けを求める音声がくり返し再生される。
3. **(ロボット)** Slackに`[<ロボット名>] レスキューモードに入りました。充電ステーションへの誘導をお願いします。`が通知される。  
   あわせてタイヤのロックが解除され、ロボットを手で押して動かせる状態になる。
4. **(利用者)** ロボットを手で押して充電ステーションまで移動させ、充電を開始する。  
   充電の方法は「3.3. ロボットを充電する」を参照すること。  
   通常モードに戻るときに充電ステーションの位置を初期位置として設定するため、必ず充電ステーションで充電すること。
5. **(ロボット)** 充電が始まったことを検知すると、ソフトウェアを起動し直して通常モードに戻る。  
   すべてのセッションが起動し、初期位置を設定できれば、Slackに`[<ロボット名>] 通常モードに戻りました。`が通知される。
6. **(利用者)** 5.で`[<ロボット名>] 通常モードへの復帰処理を終えましたが、問題があります。<内容> 確認をお願いします。`が通知された場合は、「6.3. 機能の個別再起動」に従い、該当するセッションを起動する。

※Slackへの通知は、~/indy.envの`SLACK_WEBHOOK_URL`を設定した場合のみ行われる。

### 6.3. 機能の個別再起動

特定の機能が停止した場合や、パラメータを変更した場合は、該当するセッションを個別に停止・起動する。  
手順は「3.1. ソフトウェアの終了」の「② 機能の個別終了方法」と、「2.4. ソフトウェアの起動」の「② 機能の個別起動方法」を参照すること。

### 6.4. コンテナの動作確認(サーバマシン)

サーバマシンのソフトウェアはコンテナ上で動作するが、起動スクリプト(50_grsrv_\*.sh、000_zenoh_bridge.sh)が自動でコンテナを起動するため、  
「2.4. ソフトウェアの起動」の前にコンテナを起動しておく必要はない。  
本節の手順は、コンテナ単体の動作確認やデバッグを行う場合に使用する。  
コンテナの構築手順については、[docs/手順書/サーバマシン構築.md](../手順書/サーバマシン構築.md)の「6. Apptainerの設定」参照。

1. 以下のコマンドを実行し、生成したコンテナイメージを起動する。
   ```
   cd $GUARDIAN_ROBOT_PATH/setup/container_image
   apptainer shell --nv ros2_12-6-3_on_server.sif
   ```

   以下のようなプロンプトが表示されれば起動成功。
   ```
   Apptainer>
   ```

2. コンテナを終了する場合は、以下のコマンドを実行する。
   ```
   exit
   ```
