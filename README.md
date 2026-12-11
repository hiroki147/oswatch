# OS Watch

CASIO EX-word DATAPLUS 5/6/7 (SH4A) 向けの、純正OSのタッチ状態をリアルタイムで眺めるための
小さなモニタアプリです。exword-template をベースにしています。

## 表示するもの

純正OSがタッチ処理で使っている RAM の領域を 40 ワード監視します。

- `0x8C026A40` から 40 ワード (10 行 x 4 語)
- 値が変わった語は色で分かります
  - 緑: 直近 (`RECENT_FRAMES` 以内) に変化
  - 黄: それ以前に変化したことがある
  - 灰: 変化なし
- `0x8C026A70` / `0x8C026A7C` 付近の値を X / Y 候補として表示
- `PFC_PRCR (0xA405011C)` の値も表示

タッチ座標の調査や、どの変数がタッチに連動しているかの確認に使えます。

## 操作

| 入力 | 動作 |
| --- | --- |
| BACK / POWER | 終了 |

終了時に各ワードの変化回数と最終値を `_USER\OSWATCH.LOG` に保存します
(`_USER` に書けない場合はアプリ直下の `OSWATCH.LOG`)。

## ビルド

`DEVKITSH4` と `DEVKITPRO` を設定してから:

```sh
make
```

`build/ja/OSWAT/` と `build/cn/OSWAT/` に `oswat.d01` などができます。

```sh
make install   # ~/.local/share/exword へコピー
```

実機へのインストールは libexword の `dict install OSWAT` を使います。

## ライセンス

このリポジトリは GPL-2.0 の [Gnuboy EX](https://github.com/brijohn/gnuboy-ex) をベースにした
exword-template から作成しているため、GPL-2.0 で配布します。詳細は `COPYING` を参照してください。

タッチ処理の調査には [TheRainbowPhoenix/libdataplus-ex](https://github.com/TheRainbowPhoenix/libdataplus-ex)
を参考にしています。
