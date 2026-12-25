# TweetEnabler+

> [!CAUTION]
> **TweetEnabler+は、生成AIとの対話を通じたバイブコーディングで開発しています。**
> 追加した互換処理とドキュメントにはAI生成のコード・文章が含まれます。導入前にソースと対応環境を確認してください。

旧バージョンのTwitter for iPhoneを現在のXへ接続するTweakです。[TweetEnabler 0.3.7](https://github.com/himais0giiiin/TweetEnabler)の公開ソースと、これまでに検証した通信処理・互換修正をまとめたForkです。通信先とデータ形式を補正し、旧Twitterの画面で投稿や検索などの機能を使えるようにします。

## 対応するTwitterのバージョン

|Twitter|対象のiOS|モジュール|説明|
|---|---|---|---|
|7.29.1|iOS 9以降|`TweetEnablerPlus.dylib`|[Twitter 7.29.1版](#twitter-7291版)|
|5.0.3|iOS 5〜8|`TweetEnablerPlusLegacy.dylib`|[Twitter 5.0.3版](#twitter-503版)|

公開版は`0.3.7+shima.101`です。5.0.3版は`0.3.7+shima.98`から加わりました。1つのdebに両方のモジュールが入っていて、起動したTwitterのバージョンに合うほうだけが動きます。

## インストール

[Releases](https://github.com/shima0625/TweetEnabler-plus/releases)からdebをダウンロードして端末へ転送し、端末のターミナルでインストールします。

```sh
dpkg -i /path/to/generated.deb
```

`/path/to/generated.deb`を実際のパスへ置き換え、インストール後にTwitterを開き直してください。更新前のdebも保管しておくと、以前の版へ戻せます。

## Twitter 7.29.1版

### 機能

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

### 動作環境

|項目|内容|
|---|---|
|必要な環境|脱獄済みiOS 9以降、Cydia Substrate|
|実機テスト環境|iPhone 5s / iOS 10.3.3|
|ビルド対象|armv7 / arm64|

iOS 9とarmv7はビルドまでの検証です。タイムラインでは読み込みに時間がかかったり、スクロール中に引っかかったりする場合があります。

## Twitter 5.0.3版

`src/legacy5/`の`TweetEnablerPlusLegacy.dylib`がTwitter 5.0.3の通信をアプリの中で処理します。中継サーバーは使いません。5.0.3はTwitter API v1を使います。そのリクエストを、7.29.1版と共通の処理（`src/standalone/`）で現在のXのGraphQLやREST APIに置き換えます。Xの応答は、5.0.3が読む形のJSONへ直接変換します。

リプライのエラー226、ノートツイート、リンクカード、画像のアップロードなど、7.29.1版で入れた修正は5.0.3版にも入れています。移植の対応表は[5.0.3版への移植状況](docs/LEGACY5-PORT-AUDIT.md)にまとめています。

### 動作環境

|項目|内容|
|---|---|
|必要な環境|脱獄済みiOS 5〜8、Cydia Substrate。iOS 5〜6ではTLS 1.2を使えるようにするTweak|
|実機テスト環境|iPhone 5 / iOS 6.1.4、iPhone 4S / iOS 6.1.3|
|ビルド対象|armv7|

iOS 5・7・8はビルドまでの検証です。

iOS 5〜6の標準の通信機能はTLS 1.2を使えないので、XにつなぐにはTLS 1.2を使えるようにするTweakが別に要ります。実機ではiPhone 5でSTBridge、iPhone 4SでTLSFixを使って確認しました。どちらか1つを入れてください。

### ログイン

5.0.3のログイン画面で、ユーザー名に任意の文字列、パスワードにx.comの`auth_token`（Cookieの値）を入力します。iOSの設定にあるTwitterアカウントは使いません。

### 実機で確認した機能

- ログイン、ホーム、プロフィール（自分と他人）
- ツイート、返信、画像付きツイート
- リツイートしたユーザーの一覧
- 検索、話題別（ストーリー）、おすすめユーザー
- リスト
- DMの一覧と送信
- リンクカードの表示
- プッシュ通知の受信。ツイート、@ツイート、いいね、フォローリクエストの通知を押すと、該当するツイートや画面が開きます

### 制限

- 複数枚の画像があるツイートでは、1枚目だけを表示します。5.0.3は1つのツイートに画像を1枚しか表示できません
- DMの新着はリアルタイムでは届かず、アプリを開き直すと表示されます。アプリのアイコンにバッジは付きません
- 話題別（ストーリー）はトレンドと画像検索から作っています。Xには当時の話題別に当たるAPIがありません
- 下書きは他の端末と同期されません

### TwitterBridge（Bluesky）との併用

BlueTweetyと[TwitterBridge](https://github.com/Preloading/TwitterAPIBridge)を使うと、5.0.3でBlueskyのアカウントを使えます。BlueTweetyは通信先をすべてTwitterBridgeへ書き換えます。

TweetEnabler+を同じアプリに入れると、ログイン時に`auth_token`を入力したXのアカウントの通信だけを元の通信先へ戻します。Xのアカウントの通信はTwitterBridgeのサーバーへ送られません。Blueskyのアカウントの通信には手を加えないので、そのままTwitterBridgeへ送られます。XとBlueskyのアカウントを、同じアプリに登録しておけます。

## ソースからビルドする

`src/`からTweak全体をビルドします。ビルドに必要な実装はすべてリポジトリに含まれています。生成されるパッケージには、7.29.1用の`TweetEnablerPlus.dylib`と5.0.3用の`TweetEnablerPlusLegacy.dylib`が入ります。どちらもソースから作ります。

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
|`src/standalone/`|通信・認証・データ変換の実装。7.29.1版と5.0.3版で共通|
|`src/legacy5/`|Twitter 5.0.3版のモジュール|
|`tests/`|互換処理の回帰テスト|
|`scripts/`|ソース照合、パッケージ検査、テスト用ビルド|
|`docs/`|APIの仕様、互換性、性能、参考資料|
|`HeaderRuntime/`|client header生成に使うランタイムとライセンス|

## 開発資料

### 7.29.1版

APIの接続先、パラメーター、旧形式への変換方法は[API互換処理](docs/PRIVATE-API.md)に記載しています。

- [互換性と動作環境](docs/REMAINING.md)
- [テスト方法](docs/LIVE-STATUS.md)
- [性能の計測](docs/PERFORMANCE.md)
- [解析したrequestクラス](docs/API-INVENTORY.md)
- [参考実装と出典](docs/REFERENCES.md)

### 5.0.3版

移植した修正、5.0.3版だけの対応、計測結果は[5.0.3版への移植状況](docs/LEGACY5-PORT-AUDIT.md)にまとめています。

## 作者・ライセンス

TweetEnablerの作者はhimais0giiiinです。TweetEnabler+では公開されたAPI定数を使い、検証済みの通信処理と独自の互換修正を組み合わせています。

本リポジトリのソースは0.3.7+shima.98からGNU General Public License version 3（GPLv3）で公開しています。5.0.3版はGPLv3の[TwitterAPIBridge](https://github.com/Preloading/TwitterAPIBridge)を参考に、5.0.3が使うAPIと応答の形を決めています。0.3.7+shima.97までの公開版はMITライセンスのままです。TweetEnablerの公開ソースはMITライセンスで、その著作権表示を残しています。第三者コードの著作権表示と許諾文は[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)を参照してください。同梱ランタイムの構成とライセンスは[HeaderRuntime/manifest.json](HeaderRuntime/manifest.json)にあります。各コードにはそれぞれのライセンスが適用されます。
