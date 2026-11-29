# 通信先と応答変換

Twitter 7.29.1が送るリクエストを、現在のXの経路へ接続する互換処理の開発者向け資料です。非公開APIのqueryId、必須パラメーター、応答形式は変更されることがあります。対応状況は[機能別の確認結果](REMAINING.md)、メソッドとパスの定義は[通信契約](rest-contract-coverage.json)を参照してください。

## 共通処理

通常の通信補正は`X-TweetEnabler-Internal: 1`、既存の非空`auth_token` Cookie、HTTPS、許可したXホストがそろうリクエストを対象にします。元のHTTPメソッド、本文、タイムアウト、キャッシュ方針、NSURLSessionタスクを引き継ぎます。書き込みを自動再送しません。

cards、LivePipeline、翻訳には、旧OAuthリクエストを同じアカウントの既存webセッションへ接続する処理があります。認証情報は端末内で照合し、別アカウントのキャッシュを使いません。照合用のセッションはプロセス内に最大16件・1時間保持し、tokenのSHA256で区別します。ログにCookie、CSRF、投稿本文、検索語を記録しません。

|対象|接続先|
|---|---|
|通常GraphQL|`https://api.x.com/graphql/<queryId>/<operation>`|
|ホーム|既存の`https://x.com/i/api/graphql/...`|
|通常REST v1.1|`https://api.x.com/1.1/<path>`|
|メディアアップロード|`https://upload.x.com/1.1/media/...`|
|ガイド・トレンド|`https://x.com/i/api/2/guide.json`|

通常GraphQLでは既存のnative-client用公開Bearer、通常RESTでは元web用Bearerと同じセッションを使います。ホームとガイドは実際に成功した元web経路を保持します。Bearerはクライアント識別用の値で、ユーザー認証の代わりにはなりません。

通常リクエスト用のclient headerは、Cookieを渡さない別セッションで公開素材を取得して初期化し、メソッドとパスごとに生成します。プロフィールの保存はこの準備完了を待ち、利用者が押した1回分だけ送信します。認証済みの設定取得GETも準備前には元のリクエストの開始を待機します。待機は元のタイムアウトと40秒の短い方を上限とし、キャンセル後には送信しません。設定変更のPOSTはこの待機処理の対象外です。

## リスト

旧`GET /1.1/lists/statuses.json`を、次の読み取りへ変換します。

```http
GET /graphql/UMc_lPEeKz_WiKSY8ZT7yw/ListLatestTweetsTimeline?variables=<URLENCODED_JSON>&features=<URLENCODED_JSON>&fieldToggles=<URLENCODED_JSON>
Host: api.x.com
```

`variables`は`{"listId":"<LIST_ID>","count":20}`で、続きには`cursor`を加えます。`fieldToggles`は`{"withArticleRichContentState":false}`です。Booleanの`features`は[ListCompatSpec.h](../ListCompatSpec.h)に定義しています。メンバー一覧には`/graphql/vgA6FHTOKJQ1rJ7iiHc0xw/ListMembers`を使います。

`data.list`配下のtimeline instructionsを順に読み、旧投稿一覧の配列、または`users`と数値cursorの辞書へ変換します。引用・リツイートの子投稿を独立行として重複追加しません。`legacy`がnullなら、実際のtop-level、core、avatar等の値から旧モデルを組み立てます。利用不能な項目やIDだけの参照は行にしません。

GraphQLのcursorは、セッション・リスト・一覧の種類ごとに旧max_idまたは数値cursorへ対応づけます。対応表は最大256件・1時間で、再起動用にCaches内`TEListPagination-v1.plist`へ保存します。セッションはtokenのSHA256で区別し、CookieとCSRFの実値は保存しません。ファイル権限は0600です。未知の続き位置を先頭ページへ置き換えません。変換対象はcompletion-handler版GETです。`max_id`には返却済みroot投稿IDとそのID−1を対応づけ、旧アプリが選ぶ最古投稿からも実際のBottom cursorへ続けられるようにします。

長文は`note_tweet.note_tweet_results.result.text`と専用`entity_set`から旧本文・範囲・リンクを組み立て、実際のmedia情報を保持します。本文の範囲はNSStringのUTF16長で設定し、引用・リツイートの子投稿にも同じ変換を使います。nullや空のnoteは元本文のままです。`possibly_sensitive`と`withheld`関連の属性も保持します。旧`pic.x.com`の扱いも補正し、取得済みの画像情報を旧画面へ渡します。

## ブックマーク

サーバーが返す項目順、各項目の`sortIndex`、実際のBottom cursorを引き継ぎます。項目の抽出とcursorの処理は、MITの[twscrape参照実装](REFERENCES.md)を移植したものです。

元TweetEnablerによる旧形式JSONのエンコード時に、同じcompletion内のブックマーク応答だけを補正します。投稿IDの集合とcursorの一致を確認し、元の`sortIndex`と安定した下方向行IDを渡します。コンテキストはスレッド内に限定し、不一致の応答には適用しません。初回更新では旧UIの表示キャッシュを消す命令を付けます。サーバーのブックマークを削除する命令ではありません。

取得件数の増量や、JSONの読み取り時に行IDだけを無条件に書き換える暫定策は使っていません。利用者は古い項目まで表示され、順序と重複に問題がないことを確認しています。

## プロフィール・保存検索・関係・通知

プロフィール本文の保存は`POST /1.1/account/update_profile.json`を元web用Bearerと通常client headerで送ります。本文、画像、ヘッダー画像の保存は、利用者が開き直して反映を確認しています。

保存検索の`GET /1.1/saved_searches/list.json`も元web用Bearerと通常headerを使います。native-client用Bearerでは404、元web認証では200の配列を確認しました。追加・削除、リスト管理、関係、通知の個別方針は[通信契約](rest-contract-coverage.json)にあります。読み取り成功から書き込み成功を推定しません。

## 検索・トレンド

旧タブの`result_filter`を優先してPeople、Photos、Videosへ変換し、TopとLatestは既存の対応を使います。Newsは`filter:links`、Liveは放送URLの条件による近似です。現在の専用ニュース・ライブカテゴリとの完全一致は確認していません。

トレンドは`GET /i/api/2/guide.json`の成功した元web経路を使い、旧ガイド画面へ渡します。取得した内容に合わせて旧タブを表示します。

## アンケートとカード

GraphQLの`card.legacy`を旧投稿の`legacy.card`へ渡し、key/value配列の`binding_values`を旧モデルが読む辞書へ変換します。既存登録が欠ける既知のアンケート名とdisplay mode 1/2に限定して、内蔵`T1PollingCardView`とlayout delegateを補います。

アンケートの作成は`POST https://caps.x.com/v2/cards/create.json`、投票は`POST https://caps.x.com/v2/capi/passthrough/1`を使います。作成時は旧アプリが生成する`card_data`をformに保持します。投票formのfieldは次のとおりです。各キーと値はURLエンコードします。

|field|内容|
|---|---|
|`twitter:string:card_uri`|対象の`card://<数値ID>`|
|`twitter:long:original_tweet_id`|元投稿の数値ID|
|`twitter:string:response_card_name`|対象の既知poll名|
|`twitter:string:cards_platform`|元アプリが指定した識別子|
|`twitter:string:selected_choice`|利用者が選んだ選択肢番号（1〜4）|

認証は同じアカウントの既存Cookie、対応する`x-csrf-token`、web用Bearer、メソッドとパスに対応した`x-client-transaction-id`です。パスとformのfield名は[twikitの公開実装](REFERENCES.md)を参照しました。投稿時には旧formの`card_uri`を同じ投稿のCreateTweet variablesへ引き継ぎます。利用者が選んだ選択肢と本文を保持し、追加の投票や再送は行いません。

通常の`summary`と`summary_large_image`も旧cardへ変換します。内蔵カード登録機能とタイムライン内表示を有効にし、必要な登録だけを補います。元のセンシティブ判定と非表示条件は保持します。

## 翻訳と引用

翻訳は現行Strato経路の応答を旧翻訳モデルへ変換します。旧`GET /1.1/translations/show.json?id=<ID>&dest=<言語>`を、次の経路へ変換します。翻訳先は`x-twitter-client-language`で指定し、同じアカウントの既存webセッションを使います。

```http
GET /i/api/1.1/strato/column/None/tweetId=<ID>,destinationLanguage=None,translationSource=Some(Google),feature=None,timeout=None,onlyCached=None/translation/service/translateTweet
Host: x.com
x-twitter-client-language: <LANGUAGE>
```

実装は[TranslationCompat.h](../TranslationCompat.h)にあります。取得済み投稿の表示用キャッシュはアカウントを区別し、全アカウント合計64件・10分です。走査は深さ35・4096要素までで、ホーム、検索、プロフィール、メディア、リスト、ブックマーク、投稿詳細の成功応答から保持します。

TweetDetailの`legacy`がnullの場合に旧Tweet/User辞書を補い、引用を詳細画面にも渡します。別投稿へのURLは正確なX/Twitterホストと数値status IDの場合だけ旧twitter.com形式へ補正します。写真と引用の同時表示には旧画面の制限が残ります。

## LivePipelineとDM

イベントは`GET https://api.x.com/live_pipeline/events`、購読更新は`POST https://api.x.com/1.1/live_pipeline/update_subscriptions`へ送ります。既存セッション、`LivePipeline-Session`、topic本文を保持します。

イベント受信は専用delegate sessionで行い、responseとdata chunkを元NSURLProtocolClientへ逐次渡します。保存した元completion factoryをnil handlerで呼んでdelegate deliveryを維持し、公開selectorを再度呼ぶことによる再帰を避けています。元の`stopLoading`で停止します。

DMは利用者が一覧・過去の履歴・送受信を確認した経路を保持しています。

## 動画の再生回数

[swift-x-metadata](REFERENCES.md)が参照する公開動画設定を調査し、次の経路で実際の`track.viewCount`を取得できました。

```http
POST /1.1/guest/activate.json
Host: api.x.com
Authorization: Bearer <PUBLIC_WEB_CLIENT_BEARER>

GET /1.1/videos/tweet/config/<POST_ID>.json
Host: api.x.com
Authorization: Bearer <PUBLIC_WEB_CLIENT_BEARER>
x-guest-token: <GUEST_TOKEN>
User-Agent: Mozilla/5.0
```

専用のCookieを使わないセッションで実行し、ユーザーのセッションやCSRFは送信しません。返された投稿URL、poster、動画のHTTPS配信元を照合します。`17.8M`のような省略表記はそのまま保持し、正確な整数へ展開しません。

UI用処理は動画と元投稿を対応づけ、必要になった時だけバックグラウンドで取得します。レコードは最大256件、同時に待機する取得は16件までです。取得成功値とguest tokenは900秒、失敗後の再試行待ちは120秒で、429応答後も120秒待ちます。

一覧・詳細・全画面プレイヤーは異なる表示経路を使います。実際のplayerへ動画の対応を引き継ぎ、取得した省略表記を旧ローカライズで表示する処理を追加しています。元の有効な数値、広告の表示条件、nilによる表示無効を保持します。旧設定の表示閾値には省略表記から分かる保守的な下限だけを使います。既存の有効な数値を上書きしません。UI契約テストは通過し、利用者もTwitter本体での再生回数表示を確認しました。すべてのプレイヤー経路での表示確認は完了していません。

## 静的解析一覧

[API-INVENTORY.md](API-INVENTORY.md)はrequestクラス候補の一覧です。abstract基底、呼び出し元がパスを渡すrequest、OAuth・CAPI・CDN等の別baseも含みます。base enumの対応は[api-base-urls.json](api-base-urls.json)にあります。未解決パスを通常RESTの未修復本数と読み替えたり、経路定義だけで復旧済みと扱ったりしないでください。
