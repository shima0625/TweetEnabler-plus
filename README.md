# TweetEnabler+

> [!CAUTION]
> **TweetEnabler+は、生成AIとの対話を通じたバイブコーディングで開発しています。**
> 追加した互換処理とドキュメントにはAI生成のコード・文章が含まれます。導入前にソースと対応環境を確認してください。

Twitter for iPhone 7.29.1を現在のXへ接続する、TweetEnabler 0.3.7向けの拡張です。通信先とデータ形式を補正し、旧Twitterの画面で投稿や検索などの機能を使えるようにします。

## 機能

- ホーム、通知、プロフィールの表示
- ツイート、返信、リツイート、画像付き投稿
- プロフィールの自己紹介・アイコン・ヘッダー画像の変更
- 話題・最新・ユーザー・画像・動画の検索、トレンドの表示
- リストの投稿・メンバー表示とページ送り
- ブックマークの表示とページ送り
- DMの一覧、履歴、送受信
- アンケートの作成・表示・投票
- リンクカード、翻訳、引用リツイート、動画の再生回数表示

ニュース検索はリンク付き投稿、ライブ放送検索は放送URLを含む投稿を取得します。ブックマークの追加は共有メニューから行えます。機能ごとの条件は[互換性と動作環境](docs/REMAINING.md)にまとめています。

## 動作環境

|項目|内容|
|---|---|
|Twitter|7.29.1|
|元tweak|TweetEnabler 0.3.7|
|必要な環境|脱獄済みiOS 9以降、Cydia Substrate|
|実機テスト環境|iPhone 5s / iOS 10.3.3|
|ビルド対象|armv7 / arm64|
|互換モジュールの版|`0.3.7+shima.95`|

iOS 9とarmv7はビルドまでの検証です。タイムラインでは読み込みに時間がかかったり、スクロール中に引っかかったりする場合があります。

## インストール

下記の手順で作成したdebを端末へ転送し、端末のターミナルでインストールします。

```sh
dpkg -i /path/to/generated.deb
```

`/path/to/generated.deb`を実際のパスへ置き換え、インストール後にTwitterを開き直してください。元のdebは戻す際に使うため保管しておきます。

## ソースからビルドする

現在は追加の互換モジュールをソースからビルドし、元TweetEnablerのdylibと組み合わせてdebを作成します。元の処理はそのdylibが担当するため、パッケージの生成には元TweetEnabler 0.3.7のdebが必要です。

LinuxまたはWSLで、Theos、Linux iPhone toolchain、iOS 9.3 SDK、Substrateのヘッダーとライブラリを用意します。

```sh
export THEOS=/path/to/theos
bash scripts/build.sh
```

`TC`でツールチェーン、`SDK`でSDKの場所を指定できます。ビルド結果は`TETransportFix.dylib`です。

debの生成にはPython 3.9以降、`dpkg-deb`、PATH上の`ldid`を使います。

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-build.txt
python scripts/package.py --original-deb /path/to/tweetenabler-0.3.7.deb --output-dir build
```

生成処理では元debのSHA-256を照合し、元dylibへ互換モジュールの読み込み先を追加して署名します。両アーキテクチャの元の実行コード、梱包するdylibの署名、版番号も検査します。debとソースのSHA-256は出力先の`*.manifest.json`に保存されます。出力先に`package`ディレクトリがある場合は、別の出力先を指定してください。

## ファイル構成

|場所|内容|
|---|---|
|`src/`|互換モジュールのObjective-C実装|
|`tests/`|互換処理の回帰テスト|
|`scripts/`|ビルド・テスト用ビルド・deb生成|
|`docs/`|APIの仕様、互換性、性能、参考資料|
|`HeaderRuntime/`|client header生成に使うランタイムとライセンス|

## 開発資料

APIの接続先、パラメーター、旧形式への変換方法は[API互換処理](docs/PRIVATE-API.md)に記載しています。

- [互換性と動作環境](docs/REMAINING.md)
- [テスト方法](docs/LIVE-STATUS.md)
- [性能の計測](docs/PERFORMANCE.md)
- [解析したrequestクラス](docs/API-INVENTORY.md)
- [参考実装と出典](docs/REFERENCES.md)

## 作者・ライセンス

元TweetEnablerの作者はhimais0giiiinです。TweetEnabler+では、その0.3.7に独自の互換モジュールを追加しています。

追加モジュールのソースはMITライセンスです。元TweetEnablerの配布説明にもMITの記載があります。第三者コードの著作権表示と許諾文は[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)、同梱ランタイムの構成とライセンスは[HeaderRuntime/manifest.json](HeaderRuntime/manifest.json)を参照してください。各コードにはそれぞれのライセンスが適用されます。
