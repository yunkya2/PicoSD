# PicoSD — Raspberry Pi Pico シリーズ用 microSD 子基板

PicoSD は、Raspberry Pi Pico シリーズ用の microSD カードスロット子基板です。Pico の裏面に直接装着できるため、ピンヘッダを付けずにコンパクトに利用できます。

| 子基板と Pico | 取付け後 |
| :---: | :---: |
| <img src="images/picosd-2a.jpg" alt="子基板と Pico" width="320"> | <img src="images/picosd-1.jpg" alt="Pico に取り付けた PicoSD" width="320"> |

この README では、子基板の取付けとサンプルプログラムによる動作確認を説明します。

## ご購入前に

販売するのは **microSD スロットと受動部品を実装した子基板**です。Pico への取付けには、はんだ付けが必要です。

対象はピンヘッダ未装着の Pico / Pico W / Pico 2 / Pico 2 W です。ピンヘッダ付きの Pico H / WH や、ヘッダを後付けした個体は、この直接取付け方法の対象外です。

**取り付け時の不具合による返品、交換などには対応いたしかねますのでご了承ください。**

## 基板の向き

子基板の部品がない接合面を Pico 裏面へ向け、microSD スロットのある部品面を外側へ向けます。

| 接合面：Pico に向ける面 | 部品面：取付け後に外を向く面 |
| :---: | :---: |
| <img src="images/board-top.svg" alt="子基板の接合面" width="320"> | <img src="images/board-bottom.svg" alt="子基板の部品面" width="320"> |

## Pico への取付け

<img src="images/mount-position.svg" alt="Pico 部品面から見た取付位置と端子" width="5200">

1. 子基板の接合面を Pico 裏面へ重ねます。マスキングテープなどで子基板を仮固定し、5 つ並んだ端子を Pico の 5～9 番ピンに合わせます。

   <img src="images/picosd-2.jpg" alt="子基板を仮固定する" width="400">

2. Pico のスルーホールから子基板の金属面が見えることを確認し、子基板の端を Pico 基板の幅に合わせます。

   <img src="images/picosd-3.jpg" alt="端子の位置を合わせる" width="400">

3. Pico のスルーホールとキャステレーテッドホール（側面の半円状のくぼみ）の両方にはんだを流します。はんだが十分に行き渡らないと接触不良の原因になります。

   <img src="images/picosd-4.jpg" alt="端子をはんだ付けする" width="400">

4. Pico と子基板の端子がしっかり接合していることを確認します。

   <img src="images/picosd-5.svg" alt="端子の接合図" width="400">

5. 片側の 5 つの端子をはんだ付けしたら、反対側の端子も同様に接合します。合計 8 つの端子を接合したら完成です。

   <img src="images/picosd-6.jpg" alt="はんだ付け完了後" width="470">

## 動作確認

動作確認用に、Pico を microSD カードリーダーとして動作させるサンプルを用意しています。

[サンプルのダウンロード](https://github.com/yunkya2/PicoSD/releases)

取り付けた子基板の microSD スロットに以下のように microSD カードを挿入してください。

<img src="images/picosd-7.jpg" alt="microSD カードの挿入方向" width="470">

Pico の BOOTSEL ボタンを押しながら PC の USB に接続し、リリースページから機種に対応する UF2 ファイルを書き込んでください。

| Pico の機種 | 書き込む UF2 ファイル |
| --- | --- |
| Raspberry Pi Pico | `PicoSD-pico.uf2` |
| Raspberry Pi Pico W | `PicoSD-pico_w.uf2` |
| Raspberry Pi Pico 2 | `PicoSD-pico2.uf2` |
| Raspberry Pi Pico 2 W | `PicoSD-pico2_w.uf2` |

書き込み完了後、PC からマスストレージデバイスとして認識されてカードの中身が表示されたら正常です。
SD カードの読み書き時には本体の LED が点滅します。
もし正常に認識されない場合は、カードの挿入状態や接続を確認してください。

## 接続情報

microSD 子基板は、Pico と以下の端子で接続されています。microSD カードには SPI モードで接続します。

| Pico の物理ピン番号 | 信号 | 子基板での用途 |
| ---: | --- | --- |
| 5 | GP3 | MOSI：カードへのデータ |
| 6 | GP4 | MISO：カードからのデータ |
| 7 | GP5 | CS：カード選択 |
| 8 | GND | グランド |
| 9 | GP6 | SCK：SPI クロック |
| 32 | GP27 | CD：カード検出。挿入時 Low |
| 34 | GP28 | 接合パッドあり。子基板の回路には未接続 |
| 36 | 3V3(OUT) | カード用 3.3 V 電源 |

## ライセンス

サンプルプログラムは MIT ライセンスの下で提供されます。
詳細は [LICENSE](LICENSE) ファイルをご覧ください。
