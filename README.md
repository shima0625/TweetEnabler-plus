# TweetEnabler Compatibility

Twitter for iPhone 7.29.1 / TweetEnabler 0.3.7向けの通信・応答互換モジュールです。検証端末はiPhone 5s / iOS 10.3.3。armv7・arm64をビルドしていますが、iOS 9実機は未検証です。

現在のソースは0.3.7+shima.65（twscrapeのMIT実装を移植し、ブックマークの元の並び順を旧画面へ引き継ぐ版）。.65のブックマーク表示は利用者が順序・重複とも問題なしと確認しました。翻訳用の投稿情報を既存タイムラインからも保持します（追加条件の画面確認待ち）。リストの続き取得は本体の最古投稿選択に合わせてcursor対応を修正し、.58で利用者の表示確認と3回の追加ページ取得成功を確認しました。リスト表示・リンクカード・アンケート・LivePipeline・翻訳を補正しています。翻訳は現行Strato APIの成功と利用者の画面確認が揃いました。動画再生回数などは未修復です。提示された画像＋引用の表示問題は旧画面の制限として整理し、表示拡張は対象外としました。ホームは.35の元web経路を維持し、速度調査は利用者の指示で停止しています。

**開発途中です。全APIの復活を達成した版ではありません。** LivePipeline frameworkの2クラスを加え、270 requestクラス候補を解析しています。通常RESTの222パスパターン・233メソッド/パスの組（228クラス）に加え、リスト・cards・LivePipelineを個別に扱います。これは全機能の実機成功件数ではありません。.65の参照実装からの移植、応答の対応確認、実JSONエンコードでの順序保持を含め976件の実機mock試験が通過しています。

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
|翻訳|.53でHTTP200、旧モデル変換、利用者の表示確認済み|
|画像と引用の同時表示|提示された投稿は引用データを取得済み。旧7.29.1の画面構成による制限で、表示拡張は利用者の希望により対象外|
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
