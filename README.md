# TweetEnabler Compatibility

Twitter for iPhone 7.29.1とTweetEnabler 0.3.7を組み合わせて使うための互換モジュールです。現在のX APIに合わせて通信先と応答を補正し、旧アプリの表示・操作へ渡します。

現在の互換モジュールは`0.3.7+shima.95`です。実機で検証している環境はiPhone 5s・iOS 10.3.3です。armv7とarm64をビルドしていますが、iOS 9の実機動作は未確認です。全APIの復旧は完了していません。動画の再生回数は利用者が表示を確認しました。スクロールのカクつきは未解決です。

## 導入

端末にはiOS 9以降、Cydia Substrate、Twitter 7.29.1が必要です。修正版debの作成には作者himais0giiiinが配布した元TweetEnabler 0.3.7のdebを手元に用意します。

このリポジトリのソースと元debから、下のビルド手順で修正版debを作成します。修正版debには読み込み先を追加した元tweakと互換モジュール、`HeaderRuntime`が入ります。生成したdebを端末へ転送し、端末上で次を実行してください。

```sh
dpkg -i /path/to/generated.deb
```

`/path/to/generated.deb`は転送したファイルのパスに置き換えてください。導入後はTwitterを終了して開き直します。元のdebも戻すときに使えるよう手元へ保管してください。

## ビルド

LinuxまたはWSLで、Theos、Linux iPhone toolchain、iOS 9.3 SDK、Substrateのヘッダーとライブラリを用意してください。

```sh
export THEOS=/path/to/theos
bash build.sh
```

必要に応じて`TC`と`SDK`を指定できます。出力は`TETransportFix.dylib`です。パッケージ生成時に、元tweakへこのモジュールの読み込み先を追加します。

debの作成にはPython 3.9以降、`lief`、`dpkg-deb`、PATH上の`ldid`を使います。Pythonの依存関係は仮想環境へ入れます。

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-build.txt
python package.py --original-deb /path/to/tweetenabler-0.3.7.deb --output-dir build
```

パッケージ作成処理は対象0.3.7のハッシュを照合し、元dylibへ互換モジュールの読み込み先を追加して署名します。元dylibの両アーキテクチャの`__text`が変わっていないことと、梱包するdylibの署名・版を確認します。生成したdebのSHA-256とソースファイルのハッシュは、同じ出力先の`*.manifest.json`に保存します。出力先に既存の`package`ディレクトリがある場合は停止するため、再作成時は別の出力先を指定してください。

## 対応状況

|機能|確認状況|
|---|---|
|ホーム・通知・プロフィール閲覧|表示確認済み。読み込み時間とスクロールのカクつきは既知の課題|
|投稿・返信・リツイート・画像付き投稿|利用者による操作確認あり|
|プロフィール本文・画像・ヘッダーの保存|保存後に開き直して反映を確認済み|
|検索の話題・最新・ユーザー・画像・動画|タブの変換と表示を確認済み|
|ニュース・ライブ放送の検索|リンク・放送URLによる近似検索|
|トレンド|一覧表示を確認済み|
|保存検索・リストの管理|利用者による暫定確認あり|
|リストの投稿・メンバー・画像・続きの取得|表示確認済み|
|ブックマーク|古い項目まで表示し、順序の入れ替わりと重複の解消を確認済み|
|DM|一覧・履歴・送受信を確認済み。添付やグループ等は個別未確認|
|アンケート|表示・作成・投票と保存を確認済み。過去の反映遅延の原因は未確定|
|リンクカード・翻訳・引用リツイート|表示確認あり。形式ごとの未確認条件あり|
|動画の再生回数|公開動画設定から値を取得し、利用者がTwitter本体での表示を確認済み|
|その他のAPI|経路の定義と各機能の動作確認を分けて管理|

機能ごとの条件と未確認事項は[対応状況と制限](docs/REMAINING.md)、APIの変換方法は[開発者向け資料](docs/PRIVATE-API.md)を参照してください。

## 開発と検証

`THEOS=/path/to/theos bash build-tests.sh`で、arm64向けの互換処理テストをビルドできます。用意した通信応答を使い、互換処理の変換結果を検査します。直近の実機実行では1019項目が通過しました。この件数は復旧したAPI数とは異なります。通信結果、旧モデルへの変換、実画面の表示、書き込み後の保存をそれぞれ確認しています。

- [解析したrequestクラス](docs/API-INVENTORY.md)
- [通信先と応答変換](docs/PRIVATE-API.md)
- [性能の計測結果](docs/PERFORMANCE.md)
- [参考実装と出典](docs/REFERENCES.md)
- [メソッド・パス別の通信契約](docs/rest-contract-coverage.json)

## 作者・ライセンス

追加した互換モジュールのソースはMITです。第三者コードの著作権表示と許諾文は[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)、同梱ランタイムの構成は[HeaderRuntime/manifest.json](HeaderRuntime/manifest.json)に記載しています。元TweetEnablerの配布説明にはMITの表記がありますが、元バイナリの再配布条件をこのリポジトリのライセンスで変更するものではありません。

この互換モジュールの実装・調査・文書作成には生成AIを使用しています。参考にしたプロジェクトと移植したコードの出典は、上記の資料に記載しています。
