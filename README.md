# TweetEnabler Compatibility

Twitter for iPhone 7.29.1 / TweetEnabler 0.3.7向けの通信・応答互換モジュールです。検証端末はiPhone 5s / iOS 10.3.3。armv7・arm64をビルドしていますが、iOS 9実機は未検証です。

現在のソースは`0.3.7+shima.53`。LivePipelineは.40以降で逐次受信のHTTP200と旧アプリ側の購読エラー0を確認しました。.39にあったtask生成時の再帰クラッシュは.40で修正しています。アンケートは欠けていた旧カード登録表を補完し、.44で既知の終了済み公開アンケートの選択肢・割合・総投票数を画面確認しました。受付中アンケートの手動投票もサーバー応答の選択一致と開き直し後の反映を確認しました。アンケート作成・投稿も各200と応答内cardを確認しました。前回の未保存報告の原因は未確定です。.46で通常リンクカードの詳細表示、.47でタイムライン内表示を利用者が確認しました。.48は投票の約13秒の反映遅延を調べるため、ボタン押下から送信までの計測を追加しています。遅延は未修復です。.50はリスト内の長文全文・リンク情報を保持し、nullの項目で落ち得る箇所を修正しています。実際の長文表示は確認待ちです。.51はリストの画像リンクを旧メディア認識用ドメインへ補正します。リスト内画像は利用者が復旧を確認しました。.53は旧翻訳APIの404を受けて現行Strato翻訳と旧status変換、投稿URLメタデータの旧host互換を追加し、検証中です。速度調査は利用者の指示で停止し、ホームは.35の元web経路を維持しています。

**開発途中です。全APIの復活を達成した版ではありません。** LivePipeline frameworkの2クラスを加え、270 requestクラス候補を解析しています。通常RESTの222パスパターン・233メソッド/パスの組（228クラス）に加え、リスト・cards・LivePipelineを個別に扱います。これは全機能の実機成功件数ではありません。.53で929件の実機mock試験が通過しています。

元TweetEnablerの作者はhimais0giiiinです。このリポジトリは独立した修正モジュールのソースであり、Twitter/XのIPA、復号済みバイナリ、元TweetEnablerのバイナリ、アカウント情報を含みません。元モジュールの実装を完全に置き換えるものではありません。

## 確認状況

|機能|状態|
|---|---|
|ホーム、通常検索、通知、プロフィール閲覧|HTTP/API成功とユーザー確認あり|
|投稿・返信・リツイート|既存GraphQLの通信経路を修正しユーザー確認あり|
|画像付き投稿|広範な手動確認とアップロード段階成功ログあり|
|プロフィール本文の保存|ユーザーが2回保存し反映確認済み|
|検索ユーザー・画像・動画|タブ変換を修正、ユーザー確認あり|
|ニュース・ライブ検索|専用カテゴリの完全再現ではなく、リンク・放送URLフィルタによる近似|
|トレンド|旧ガイドUIとweb経路を保持、表示確認済み|
|保存検索|一覧GET成功。追加・削除はユーザーによる暫定確認|
|リスト作成・メンバー追加・削除等|一部POST 200、ユーザーによる暫定確認|
|リスト内投稿・メンバー表示|.32で96〜101投稿・20メンバーを変換し、ユーザー表示確認済み|
|動画の再生回数|未解決。投稿の表示回数を流用しない|
|その他のAPI|[全クラス台帳](docs/API-INVENTORY.md)を参照。多くは個別実機確認待ち|
|DM|ユーザーが一覧・過去メッセージ・送受信の正常動作を確認。経路を維持|
|アンケートの作成/投票|作成・投稿の200/応答内card、投票の選択一致と開き直し後反映を確認。反映遅延は調査中|
|通常リンクカード|.47で詳細画面・タイムライン内の表示を利用者が確認|
|リアルタイム更新|LivePipelineの現行パス/既存web認証を保持する補正を追加。取得GET開始を確認、購読更新結果は未確認|

## ビルド

Theos、iOS 9.3 SDK、Linux iPhone toolchain、Substrateのヘッダー/ライブラリが必要です。SDKやApple製バイナリは同梱しません。

```sh
export THEOS=/path/to/theos
bash build.sh
```

必要に応じて`TC`、`SDK`を設定できます。出力は`TETransportFix.dylib`です。インストール先は`/Library/Application Support/TweetEnabler/TETransportFix.dylib`。`HeaderRuntime`も同じディレクトリに置く必要があります。

ローカル検証パッケージは、元TweetEnablerにこのモジュールを読む`LC_LOAD_DYLIB`を追加して署名する方式です。元のarmv7/arm64の`__text`は変更前後を照合しています。元debを自分で用意し、Linux/WSL上で次のように生成できます。Pythonの`lief`、`dpkg-deb`、PATH上の`ldid`が必要です。解析対象0.3.7のSHA256を照合し、未知のバイナリは受け付けません。

```sh
python3 package.py --original-deb /path/to/tweetenabler-0.3.7.deb --output-dir build
```

出力先に既存のpackageディレクトリがある場合は削除せず停止します。再作成は別の出力ディレクトリを指定してください。

`THEOS=/path/to/theos bash build-tests.sh`でarm64向けの`native-tests`をビルドできます。`native-tests.m`は偽のNSURLSessionタスクを使った互換処理の回帰テストです。外部API成功を証明するテストではありません。iOS実機ではflat形式・動画metricの区別・cardsのアカウント分離・LivePipeline・pollの旧形式化を含む852項目が通過しています。

## 資料

- [非公開APIの経路・リクエスト・応答変換](docs/PRIVATE-API.md)
- [解析した全requestクラス](docs/API-INVENTORY.md)
- [遅延の計測方法と結果](docs/PERFORMANCE.md)
- [参考プロジェクトと出典](docs/REFERENCES.md)
- [未完了の項目と検証条件](docs/REMAINING.md)
- [機械可読な通信契約](docs/rest-contract-coverage.json)

この追加モジュールはMITです。第三者ランタイムのライセンスは`HeaderRuntime/manifest.json`および各LICENSE/NOTICEを参照してください。元TweetEnablerのライセンス表記は配布元説明にMITとありますが、このリポジトリのMIT表記は元バイナリやApple/Xの資産への権利を追加するものではありません。
