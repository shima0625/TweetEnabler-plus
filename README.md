# TweetEnabler+

> [!CAUTION]
> **TweetEnabler+は、生成AIとの対話を通じたバイブコーディングで開発しています。**
> 追加した互換処理とドキュメントにはAI生成のコード・文章が含まれます。導入前にソースと対応環境を確認してください。

Twitter for iPhone 7.29.1を現在のXへ接続するTweakです。[TweetEnabler 0.3.7](https://github.com/himais0giiiin/TweetEnabler)の公開ソースと、これまでに検証した通信処理・互換修正をまとめたForkです。通信先とデータ形式を補正し、旧Twitterの画面で投稿や検索などの機能を使えるようにします。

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

追加の共有メニューと投稿詳細のおすすめは取り除いています。Twitter標準の共有メニューと、投稿に対する返信は引き続き使えます。

## 動作環境

|項目|内容|
|---|---|
|Twitter|7.29.1|
|ベース|TweetEnabler 0.3.7|
|必要な環境|脱獄済みiOS 9以降、Cydia Substrate|
|実機テスト環境|iPhone 5s / iOS 10.3.3|
|ビルド対象|armv7 / arm64|
|公開版|`0.3.7+shima.97`|

iOS 9とarmv7はビルドまでの検証です。タイムラインでは読み込みに時間がかかったり、スクロール中に引っかかったりする場合があります。

## インストール

[Releases](https://github.com/shima0625/TweetEnabler-plus/releases)からdebをダウンロードして端末へ転送し、端末のターミナルでインストールします。

```sh
dpkg -i /path/to/generated.deb
```

`/path/to/generated.deb`を実際のパスへ置き換え、インストール後にTwitterを開き直してください。更新前のdebも保管しておくと、以前の版へ戻せます。

## ソースからビルドする

`src/`からTweak全体をビルドします。ビルドに必要な実装はすべてリポジトリに含まれています。生成されるパッケージには、ソースから作った`TweetEnablerPlus.dylib`が入ります。

LinuxまたはWSLで、Theos、Linux iPhone toolchain、iOS 9.3 SDK、Substrateのヘッダーとライブラリを用意します。パッケージの検査にはPython 3.9以降と`requirements-build.txt`のライブラリ、生成にはTheosのdeb作成ツールを使います。

```sh
export THEOS=/path/to/theos
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-build.txt
make package
```

Theos標準のMakefileでコンパイル、署名、deb生成まで実行します。debと`*.manifest.json`は`packages/`に出力されます。`make`だけを実行すると、コンパイルと署名まで行います。

生成処理ではarmv7・arm64の構成、署名、版番号、対応するiOSの最低バージョンを検査します。ビルド時のソースと現在のソースを照合し、変更があれば再ビルドを求めます。manifestにはdebとソースのSHA-256を記録します。

## ファイル構成

|場所|内容|
|---|---|
|`Makefile`・`control`・`TweetEnablerPlus.plist`|Theosのビルド設定、パッケージ情報、適用するアプリ|
|`TEConfig.h`|TweetEnablerの公開ソースから引き継いだAPI定数|
|`src/`|Tweak本体と互換処理のObjective-C実装|
|`src/standalone/`|通信・認証・データ変換の実装|
|`tests/`|互換処理の回帰テスト|
|`scripts/`|ソース照合、パッケージ検査、テスト用ビルド|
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

TweetEnablerの作者はhimais0giiiinです。TweetEnabler+では公開されたAPI定数を使い、検証済みの通信処理と独自の互換修正を組み合わせています。

本リポジトリのソースはMITライセンスです。TweetEnablerの公開ソースもMITライセンスです。第三者コードの著作権表示と許諾文は[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)、同梱ランタイムの構成とライセンスは[HeaderRuntime/manifest.json](HeaderRuntime/manifest.json)を参照してください。各コードにはそれぞれのライセンスが適用されます。
