# Indyハードウェア仕様書

## 1. ハードウェア構成
### 本体構成
Indyを構成している機器の一覧を以下に示す。

|No|機器名|位置|役割|画像|
|---|---|---|---|---|
|1|RealSense|頭部|画像認識用|<img src="image/indy_head_rs.png" width="160" height="118" />|
|2|眼球ディスプレイ|頭部|眼の映像投影用|<img src="image/indy_head_eye.png" width="160" height="118" />|
|3|モータ ×3|頭/首部|首、上半身動作用|<img src="image/indy_neck_motor.png" width="160" height="118" />|
|4|LiDAR|胸部|HumanTracker用|<img src="image/indy_upperbody_lidar.png" width="160" height="118" />|
|5|マイクロホンアレイ|胸部、背面|音声取得用|<img src="image/indy_upperbody_microphone.png" width="160" height="118" />|
|6|腕用モータ 左右各4つ|左右腕部|腕制御用|<img src="image/indy_arm_motor.png" width="160" height="118" />|
|7|スピーカー ×2|ローバ上|発話用|<img src="image/indy_lowerbody_speaker.png" width="160" height="118" />|
|8|ローバ|ー|移動用|<img src="image/indy_rover.png" width="160" height="118" />|
|9|LiDAR ×2|足元|自己位置推定/ナビゲーション用|<img src="image/indy_rover_lidar.png" width="160" height="118" />|
|10|RealSense ×2|足元|ナビゲーション用|<img src="image/indy_rover_rs.png" width="160" height="118" />|
|11|バンパセンサ|足元|衝突感知用|<img src="image/indy_rover_bumper.png" width="160" height="118" />|

### 背面パネル
Indyの背面には、非常停止ボタンと、電源ボタン・端子類を備えたパネルがある。

<img src="image/indy_back_panel.jpg" width="480" />

|No|名称|説明|
|---|---|---|
|①|電源ボタン|ロボットの電源を入/切する。点灯中は電源ON。|
|②|LAN端子|有線LAN接続用。デフォルトのIPアドレスは`192.168.5.10/24`。|
|③|USB-C端子|USB-Cケーブル接続用。差し込む向き(上下・裏表)があるため注意すること。|
|④|電気のプラグ ×2|赤・黒の2個。|
|⑤|ヒューズ|—|
|⑥|非常停止ボタン|押下することで、以下の機器への電源供給が遮断される。<br>・No.3 モータ<br>・No.6 腕用モータ<br>・No.8 ローバ<br>・No.11 バンパセンサ|

### 充電
Indyは、ローバ背面の充電口に充電ステーションの充電器を差し込んで充電する。

|Indy背面の充電口|充電ステーション側の充電器|
|---|---|
|<img src="image/indy_charge_port.jpg" width="240" />|<img src="image/indy_station_charger.jpg" width="240" />|

充電の状態は、充電器本体のランプ(下の写真の右側)で確認できる。

|ランプ|状態|
|---|---|
|オレンジ色に点滅|充電中|
|緑色に点滅|充電停止(100%近くまで充電済み)|

<img src="image/indy_charger_lamp.jpg" width="320" />
