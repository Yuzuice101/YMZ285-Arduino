# YMZ285 Arduino Library v0.1.0

Arduino Nano R4 + Yamaha YMZ285-D 用の SSG テストモード制御ライブラリ。
既に実機で確認した制御コードのライブラリ化。PCM・内蔵シーケンサ制御には対応しません。

## 導入
1. Arduino IDE → スケッチ → ライブラリをインクルード → .ZIP形式のライブラリをインストール
2. 配布ZIPを選ぶ（解凍不要）。
3. ファイル → スケッチ例 → YMZ285 → BasicTone を選ぶ。
4. ボードを Arduino Nano R4、ポートを実機に設定して書き込む。
5. BasicTone で4秒間440Hz、2秒間無音を繰り返す。次に FullTest。
   FullTest のシリアルモニタは115200 bps。音量15とハードウェアエンベロープは
   最大レベルになるのでオーディオインターフェースの入力ゲインを下げておく。

## 配線（実機で検証した構成）
| YMZ285-D 信号 | ICピン | Nano R4 |
|---|---:|---|
| /RESET | 1 | D12 |
| XI | 3 | 外部4.1943 MHz |
| WE (test mode) | 5 | D11 |
| /A0 (test mode) | 6 | D10 |
| D0 | 7 | D9 |
| D1 | 8 | D8 |
| D2 | 9 | D7 |
| D3 | 10 | D6 |
| D4 | 11 | D5 |
| D5 | 12 | D4 |
| D6 | 13 | D3 |
| D7 | 14 | D2 |

既存の電源・GND・テスト端子（TEST1=H、TEST2=L）・SO出力の配線は維持。
SO → 1kΩ直列 → 104 C0G (100nF) をGNDへ、そこから既存の音声入力回路へ。
音源出力はスピーカーを直接駆動せず、高インピーダンスの適切な音声入力へ。
電源を切って配線を変更すること。外部クロックは本ライブラリでは生成しない。
メーカー指定の発振周波数は4.096MHz。4.1943MHzは今回の実機で使った規定外の設定。
テストモードはメーカーの通常用途ではなく、正式に保証された外部SSGインターフェースではない。

## 最小例
```cpp
#include <YMZ285.h>
YMZ285 psg;
void setup() {
  if (!psg.begin()) return;
  psg.noteOn(0, 60, 95);
  psg.noteOn(1, 64, 85);
  psg.noteOn(2, 67, 85);
  delay(3000);
  psg.allNotesOff();
}
void loop() {}
```

## 設定を変える
標準コンストラクタは現在の配線を使う。カスタム設定は生成時に渡す。
```cpp
YMZ285::Config makeConfig() {
  YMZ285::Config c;
  c.clockHz = 4194300UL;
  c.resetPin = 12;
  c.wePin = 11;
  c.addressPin = 10;
  c.busWaitUs = 20;
  // c.dataPins[0] ... c.dataPins[7] は D0 ... D7 の順
  return c;
}
YMZ285 psg(makeConfig());
```
WEはLOW待機、HIGHパルス、LOW終了。アドレスをバスに設定した後 /A0=HIGH、
WEパルス、/A0=LOW、データを設定、WEパルス。
各待ち時間は20µs。1レジスタの明示的待機は約200µs + GPIO処理時間。
アドレス極性・WE極性は実機成功条件として固定。短い待ち時間は未検証。
RESETはLOW 100ms、HIGH 100ms、その後全SSGレジスタを初期化。

## API
チャンネル番号は 0=A、1=B、2=C。YMZ285::A/B/C も使用可。
bool関数は成功時true、未初期化・無効引数などはfalse。範囲外の引数は原則書き込まない。
begin() はピン重複・クロック0・待機0（およびボードが定義するピン数）をチェック。
GPIOの利用可否や他周辺機能との衝突は使用者が確認すること。

| 関数 | 内容 |
|---|---|
| begin() | ピン初期化 + reset |
| reset() | ハードウェアリセット + SSG初期化 |
| writeRegister(reg,value) | R0～R13を直接書き込み（予約ビットはマスク） |
| cachedRegister(reg,value) | 最後に書いた値を参照。実際の読み戻しではない |
| setPeriod(ch,period) | トーン周期 1～4095 |
| setFrequency(ch,hz) | Hzから周期へ四捨五入 |
| frequencyToPeriod(hz,period) | 計算のみ。範囲外はfalse |
| setVolume(ch,vol) | 固定音量0～15。0は消音。エンベロープ解除 |
| setMixer(toneMask,noiseMask) | 各3bit、1が有効。A=1 B=2 C=4 |
| setNoise(period) | 0～31。0の詳細な実機挙動は未検証 |
| setEnvelope(period,shape) | 1～65535、形状0～15。R13書込みで開始 |
| triggerEnvelope(shape) | R13のみ書き込み、再トリガ |
| enableEnvelope(ch) | 指定chに共通エンベロープを接続 |
| noteOn(ch,note,velocity) | MIDI 0～127、velocity 0はnoteOff |
| noteOff(ch) | 指定物理chの音量を0にする |
| allNotesOff() | 3chの音量0。ミキサー状態は保持 |
| muteAll() | 全音量0 + トーン・ノイズ無効 |
| midiFrequency(note) | A4=440Hz、十二平均律 |
| velocityToVolume(velocity) | 0→0、1～127→1～15 |
| clockHz() | 設定した入力クロック |

トーン周期 TP に対し f=clockHz/(16*TP)。4.1943MHzでは最小約64.02Hz、
MIDIノートでは通常36(C2)以上が再生可能。低音などの周期範囲外はfalseで通知。
velocityの変換はDACステップへの単調な近似であり、振幅リニアではない。
NoteOnは対象chだけトーン有効・ノイズ無効にし、他chのミキサー状態を保持する。
周波数変更は2レジスタ書込みのため原子的ではない。NoteOnでは一旦対象ch音量0にする。

### レジスタ
| R | 機能 |
|---|---|
| 0/1,2/3,4/5 | A/B/C トーン周期（下位8bit,上位4bit） |
| 6 | ノイズ周期5bit |
| 7 | ミキサー。bit0～2はトーン無効、bit3～5はノイズ無効 |
| 8～10 | 音量0～15、bit4=エンベロープ |
| 11/12 | エンベロープ周期下位/上位 |
| 13 | エンベロープ形状（AY互換想定） |

ノイズジェネレータとエンベロープは3chで共有。形状0x09の減衰は
旧テストの周期65535で確認済み。他の形状、周期0、予約レジスタは未検証。
raw writeRegister は周期0も許すが、通常は型付きAPIを使う。
キャッシュはライブラリ以外がレジスタを変更しないことが前提。
割り込み内や複数スレッドから並列呼び出ししない。

## サンプル
- BasicTone: A 440Hzと消音。
- FullTest: A/B/C、音程、音量、ノイズ、3和音、減衰、音階、ミュート。約105秒/周。
- Melody: オリジナルの短い旋律と低音。
- MIDI_Note: MIDIノート・velocity・時刻・割当済み物理voiceによるイベント再生。
  millis()で処理し、loop内に演奏用delayを入れていない。

## 将来のMIDI拡張
この版はMIDI通信・SMFパーサを内蔵しない。低レベル音源層とイベント層を分離。
PC変換: SMFのテンポマップを適用してミリ秒に変換、3voiceへ割り振って
MIDI_Note形式の配列を生成する。音域外・4音以上の扱いは変換側で決める。
リアルタイム: MIDIパーサはNote On/Off、velocity 0、running status、
必要ならCC64/123・pitch bendを解釈して物理chに割り振る。
voiceスティーリング時は古いnote offが新しい音を消さないよう、
MIDIチャンネル/ノートとvoiceの対応を演奏層で管理する。
DIN MIDIは規格に合う受信回路を経由してUARTへ（直結しない）。
USB MIDIデバイス対応はNano R4のUSBコア/ライブラリの別途確認が必要。
音源制御関数は通信方式に依存しない。

## 検証範囲
旧スケッチの実機録音003～005で、HIGH WE、アドレス極性、20µs待機、
16分周、A/B/C、音量、ノイズ、3和音、減衰形状0x09、ミュートを確認済み。
ライブラリ版で単体発音成功の報告あり。全項目の再検証・MIDIイベント再生、
他ボード・他クロック・全エンベロープ形状・高速化は未実機確認。
