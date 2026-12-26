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

公開版は`0.3.7+shima.105`です。5.0.3版は`0.3.7+shima.98`から加わりました。1つのdebに両方のモジュールが入っていて、起動したTwitterのバージョンに合うほうだけが動きます。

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
- 写真アプリなどの共有シートからの画像付き投稿
- プロフィールの自己紹介・アイコン・ヘッダー画像の変更
- 話題・最新・ユーザー・画像・動画の検索、トレンドの表示
- リストの投稿・メンバー表示とページ送り
- ブックマークの表示とページ送り
- DMの一覧、履歴、送受信
- アンケートの作成・表示・投票
- リンクカード、翻訳、引用リツイート、動画の再生回数表示

ニュース検索はリンク付き投稿、ライブ放送検索は放送URLを含む投稿を取得します。ブックマークの追加は共有メニューから行えます。機能ごとの条件は[互換性と動作環境](docs/REMAINING.md)にまとめています。

TweetEnablerが共有メニューに足していた項目と、投稿の詳細画面に出るおすすめは取り除いています。Twitter標準の共有メニューと投稿への返信は使えます。

### 動作環境

|項目|内容|
|---|---|
|必要な環境|脱獄済みiOS 9以降、Cydia Substrate|
|実機テスト環境|iPhone 5s / iOS 10.3.3|
|ビルド対象|armv7 / arm64|

iOS 9とarmv7の端末では、ビルドまでしか確認していません。タイムラインでは読み込みに時間がかかったり、スクロール中に引っかかったりする場合があります。

## Twitter 5.0.3版

`src/legacy5/`の`TweetEnablerPlusLegacy.dylib`がTwitter 5.0.3の通信をアプリの中で処理します。中継サーバーは使いません。

5.0.3が送るTwitter API v1のリクエストを、現在のXのGraphQLやREST APIに置き換えます。この処理は7.29.1版と共通で、`src/standalone/`にあります。Xの応答は、5.0.3が読める形のJSONに変換します。

リプライのエラー226、ノートツイート、リンクカード、画像のアップロードなどの修正は、7.29.1版と同じものを5.0.3版にも入れています。どの修正を移植したかは[5.0.3版への移植状況](docs/LEGACY5-PORT-AUDIT.md)にまとめています。

### 動作環境

|項目|内容|
|---|---|
|必要な環境|脱獄済みiOS 5〜8、Cydia Substrate。iOS 5〜6ではTLS 1.2を使えるようにするTweak|
|実機テスト環境|iPhone 5 / iOS 6.1.4、iPhone 4S / iOS 6.1.3|
|ビルド対象|armv7|

iOS 5・7・8では、ビルドまでしか確認していません。

iOS 5〜6の標準の通信機能ではTLS 1.2を使えないため、そのままではXにつながりません。TLS 1.2を使えるようにするSTBridgeかTLSFixの、どちらか1つを入れてください。実機では、iPhone 5でSTBridge、iPhone 4SでTLSFixを使って確認しました。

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
- 話題別（ストーリー）はトレンドと画像検索から作っています。今のXには、当時の話題別と同じ内容を返すAPIがありません
- 下書きは他の端末と同期されません

### TwitterBridge（Bluesky）との併用

[TwitterBridge](https://github.com/Preloading/TwitterAPIBridge)のサーバーを使うと、5.0.3でBlueskyのアカウントを使えます。ログイン画面の歯車から詳細設定を開き、APIルートにサーバーのアドレスを入れてログインします。APIルートはアカウントごとに保存されるので、アカウントごとに別のサーバーを使えます。XとBlueskyのアカウントは、1つのアプリに一緒に登録できます。

5.0.3は、画像の投稿とストリーミングの送信先だけが固定されています。TweetEnabler+は、この2つもアカウントのAPIルートへ送ります。`auth_token`でログインしたXのアカウントは、APIルートが入っていてもXにつなぎます。

BlueTweetyは通信先をすべてTwitterBridgeへ書き換えます。一緒に使う場合、TweetEnabler+はXのアカウントの通信を元の通信先へ戻します。APIルートを入れずにログインしたBlueskyのアカウントには、BlueTweetyが必要です。

## ソースからビルドする

`src/`からTweak全体をビルドします。必要なソースはすべてリポジトリに含まれています。できあがるdebには、7.29.1用の`TweetEnablerPlus.dylib`と5.0.3用の`TweetEnablerPlusLegacy.dylib`が入ります。

LinuxまたはWSLで、Theos、Linux iPhone toolchain、iOS 9.3 SDK、Substrateのヘッダーとライブラリを用意します。debの作成にはTheosのツール、検査にはPython 3.9以降と`requirements-build.txt`のライブラリを使います。

```sh
export THEOS=/path/to/theos
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-build.txt
make package
```

`make package`は、コンパイルと署名をしてdebを作ります。debと`*.manifest.json`は`packages/`に出力されます。`make`だけを実行した場合は、コンパイルと署名までで終わります。

debを作るときに、armv7・arm64の構成、署名、バージョン番号、対応するiOSの最低バージョンを検査します。ビルドしたあとにソースが変わっていれば、再ビルドを求めます。`*.manifest.json`には、debとソースのSHA-256を記録します。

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
|`HeaderRuntime/`|client headerの生成に使うランタイムと、そのライセンス|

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

## 謝辞

- [TweetEnabler](https://github.com/himais0giiiin/TweetEnabler)（[@himais0giiiin](https://github.com/himais0giiiin)）: TweetEnabler+の元になったTweakです
- [TwitterAPIBridge](https://github.com/Preloading/TwitterAPIBridge)（[@Preloading](https://github.com/Preloading)）: 5.0.3版で、APIと応答の形を参考にしました
- [XClientTransaction](https://github.com/iSarabjitDhiman/XClientTransaction)（[@iSarabjitDhiman](https://github.com/iSarabjitDhiman)）、[twscrape](https://github.com/vladkens/twscrape)（[@vladkens](https://github.com/vladkens)）、[twikit](https://github.com/d60/twikit)（[@d60](https://github.com/d60)）: Xとの通信の実装で参考にしました

ほかに参考にした資料は[参考実装と出典](docs/REFERENCES.md)にまとめています。

## 作者・ライセンス

TweetEnablerの作者はhimais0giiiinです。TweetEnabler+は、TweetEnablerが公開しているAPI定数を使い、検証済みの通信処理と独自の互換修正を組み合わせています。

TweetEnabler+のライセンスは、バージョンによって違います。

- 0.3.7+shima.98以降：GNU General Public License version 3（GPLv3）
- 0.3.7+shima.97以前：MITライセンス

元のTweetEnablerは、2026年12月24日にMITライセンスからGPLv3へ変わりました。TweetEnabler+にはMITライセンスだったころのコードも含まれるため、当時の著作権表示を残しています。

5.0.3版は、GPLv3の[TwitterAPIBridge](https://github.com/Preloading/TwitterAPIBridge)を参考に、5.0.3が使うAPIと応答の形を決めています。

第三者のコードには、それぞれのライセンスが適用されます。著作権表示と許諾文は[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)に、同梱ランタイムの構成とライセンスは[HeaderRuntime/manifest.json](HeaderRuntime/manifest.json)にあります。
