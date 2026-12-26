# Neko Project II for Brain

SHARP Brain（第3世代・第4世代、Windows CE搭載モデル）で動くPC-9801エミュレータです。
YUI氏作成の[Neko Project II](https://yui.ne.jp/np2/)をもとに、Brainのキーボードで数字や記号、カナ・ローマ字入力ができるよう改変しています。

## ダウンロード

実行ファイルは[Releases](https://github.com/gonzares-aaa/np24brain/releases)からダウンロードできます。
zipには`AppMain.exe`、`Index.din`、`AppMain.cfg`、`Readme.html`、`make_AppMain_cfg.bat`が入っています。別途必要なのは`gx.dll`だけです（入手先はReadmeのインストール方法をご覧ください）。

## インストールと使い方

インストール手順、キー割り当て、追加機能（カーソルキー／テンキー切り替え、どこでもセーブ、マウス、入力状態表示など）の詳細は、[np2/Readme.md](np2/Readme.md)にまとめています。
初めての方は、まずそちらをご覧ください。

日本語フォントの文字化けを避けるため、起動前にceOpenerを一度起動して終了しておく必要があります（詳細はReadmeの「注意事項」）。

紹介記事：[電子辞書で動くPC-9801エミュレータ](https://emu4brain.hatenablog.com/entry/2026/05/05/140653)

## 動作環境

- SHARP Brainシリーズ 第3世代・第4世代（Windows CE搭載モデル）
- 第4世代モデル（PW-SB5, 6, 7を除く）は非公式アプリの起動制限があるため、[exeopener v2](https://brain.fandom.com/ja/wiki/%E3%82%A2%E3%83%97%E3%83%AA%E3%81%AE%E8%B5%B7%E5%8B%95%E6%96%B9%E6%B3%95)を使って起動してください。本体を`AppMain_.exe`に改名し、exeopener v2を`AppMain.exe`として同じフォルダに置く方式です
- 第5世代以降のモデルではWindows CEが搭載されていないため動作しません

## 著作権・ライセンス

ベースとなるエミュレータコアはYUI氏のNeko Project II、ローマ字入力機能は福永省三氏のQUASI88のソースコードを使用しています。
各コードの著作権は原著作者に帰属します。ライセンスの詳細は[np2/Readme.md](np2/Readme.md)およびソースコード内のヘッダー表記をご確認ください。

---

以下はオリジナルのNeko Project IIのREADMEです。

# Neko Project II

## Overview
- [NEC](https://www.nec.com/) [PC-9801](https://ja.wikipedia.org/wiki/PC-9800%E3%82%B7%E3%83%AA%E3%83%BA) Emulator

## Reference
- WebPage: https://yui.ne.jp/np2/
- Subversion: http://amethyst.yui.ne.jp/svn/pc98/np2/trunk

## Features
- PC-9801VX21 emulation
- FM Sounds (YAMAHA YM2203, YM2608) and PCM (86PCM)
- Roland MPU-PC98II(MIDI)

## Author
- twitter: https://x.com/yuinejp
