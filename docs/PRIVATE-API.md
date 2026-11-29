# API互換処理

Twitter 7.29.1が送るリクエストを、現在のXの経路へ接続する互換処理の開発者向け資料です。非公開APIのqueryId、必須パラメーター、応答形式は変更されることがあります。機能ごとの条件は[互換性と動作環境](REMAINING.md)、メソッドとパスの定義は[通信契約](rest-contract-coverage.json)を参照してください。

## 共通処理

通常の通信補正は`X-TweetEnabler-Internal: 1`、既存の非空`auth_token` Cookie、HTTPS、許可したXホストがそろうリクエストを対象にします。HTTPメソッド、本文、タイムアウト、キャッシュ方針、NSURLSessionタスクを引き継ぎます。書き込みはアプリでの送信操作1回に対応します。

cards、LivePipeline、翻訳には、旧OAuthリクエストを同じアカウントの既存webセッションへ接続する処理があります。認証情報を端末内で照合し、同じアカウントのキャッシュを参照します。照合用のセッションはプロセス内に最大16件・1時間保持し、tokenのSHA256で区別します。ログの内容は通信状態と件数などの診断情報に限定しています。

|対象|接続先|
|---|---|
|通常GraphQL|`https://api.x.com/graphql/<queryId>/<operation>`|
|ホーム|既存の`https://x.com/i/api/graphql/...`|
|通常REST v1.1|`https://api.x.com/1.1/<path>`|
|メディアアップロード|`https://upload.x.com/1.1/media/...`|
|ガイド・トレンド|`https://x.com/i/api/2/guide.json`|

通常GraphQLでは既存のnative-client用公開Bearer、通常RESTではweb用Bearerと同じセッションを使います。ホームとガイドは実際に成功したweb経路を保持します。Bearerはクライアントを識別し、ユーザーの認証には既存セッションを使います。

通常リクエスト用のclient headerは、Cookieを渡さない別セッションで公開素材を取得して初期化し、メソッドとパスごとに生成します。プロフィールの保存は準備完了を待ってから、保存操作1回分を送信します。認証済みの設定取得GETも準備前にはリクエストの開始を待機します。待機の上限はリクエストのタイムアウトと40秒の短い方です。キャンセルすると待機中の送信も取り消します。設定変更のPOSTはこの待機処理の対象外です。

## リスト

旧`GET /1.1/lists/statuses.json`を、次の読み取りへ変換します。

```http
GET /graphql/UMc_lPEeKz_WiKSY8ZT7yw/ListLatestTweetsTimeline?variables=<URLENCODED_JSON>&features=<URLENCODED_JSON>&fieldToggles=<URLENCODED_JSON>
Host: api.x.com
```

`variables`は`{"listId":"<LIST_ID>","count":20}`で、続きには`cursor`を加えます。`fieldToggles`は`{"withArticleRichContentState":false}`です。`features`の真偽値は[ListCompatSpec.h](../src/ListCompatSpec.h)に定義しています。メンバー一覧には`/graphql/vgA6FHTOKJQ1rJ7iiHc0xw/ListMembers`を使います。

`data.list`配下のtimeline instructionsを順に読み、旧投稿一覧の配列、または`users`と数値cursorの辞書へ変換します。引用・リツイートの子投稿は親投稿に関連づけます。`legacy`がnullなら、実際のtop-level、core、avatar等の値から旧モデルを組み立てます。行の生成対象は、表示に必要なデータを持つ投稿とユーザーです。

GraphQLのcursorは、セッション・リスト・一覧の種類ごとに旧max_idまたは数値cursorへ対応づけます。対応表は最大256件・1時間で、再起動用にCaches内`TEListPagination-v1.plist`へ保存します。セッションはtokenのSHA256で区別し、認証情報はプロセス内で管理します。ファイル権限は0600です。続きの取得には、対応表に登録されたページ位置を使います。変換対象はcompletion-handler版GETです。`max_id`には返却済みroot投稿IDとそのID−1を対応づけます。この対応により、旧アプリが選ぶ最古投稿からも実際のBottom cursorで続きを取得できます。

長文は`note_tweet.note_tweet_results.result.text`と専用`entity_set`から旧本文・範囲・リンクを組み立てます。実際のmedia情報も保持します。本文の範囲はNSStringのUTF16長で設定し、引用・リツイートの子投稿にも同じ変換を使います。nullや空のnoteは既存の本文のままです。`possibly_sensitive`と`withheld`関連の属性も保持します。旧`pic.x.com`の扱いも補正し、取得済みの画像情報を旧画面へ渡します。

## ブックマーク

サーバーが返す項目順、各項目の`sortIndex`、実際のBottom cursorを引き継ぎます。項目の抽出とcursorの処理は、MITの[twscrape参照実装](REFERENCES.md)を移植したものです。

旧形式JSONのエンコード時に、同じcompletion内のブックマーク応答だけを補正します。投稿IDの集合とcursorの一致を確認し、サーバーが返す`sortIndex`と安定した下方向行IDを渡します。コンテキストはスレッド内に限定し、補正は一致した応答だけに適用します。初回更新では旧UIの表示キャッシュを消す命令を付けます。対象は画面内の表示キャッシュです。

古い項目までのページ送りと、取得順に沿った重複のない表示を実機で確認しています。

## プロフィール・保存検索・関係・通知

プロフィール本文の保存は`POST /1.1/account/update_profile.json`をweb用Bearerと通常client headerで送ります。本文、画像、ヘッダー画像は、保存後の再表示まで実機で確認しています。

保存検索の`GET /1.1/saved_searches/list.json`もweb用Bearerと通常headerを使います。native-client用Bearerでは404、web認証では200の配列を確認しました。追加・削除、リスト管理、関係、通知の個別方針は[通信契約](rest-contract-coverage.json)にあります。書き込みの検証では、保存後の再取得も確認します。

## 検索・トレンド

旧タブの`result_filter`を優先してPeople、Photos、Videosへ変換し、TopとLatestは既存の対応を使います。Newsは`filter:links`、Liveは放送URLの条件による近似です。検索対象はリンク付き投稿と放送URLを含む投稿で、現行Xの専用カテゴリとは内容が異なります。

トレンドは`GET /i/api/2/guide.json`の成功したweb経路を使い、旧ガイド画面へ渡します。取得した内容に合わせて旧タブを表示します。

## アンケートとカード

GraphQLの`card.legacy`を旧投稿の`legacy.card`へ渡し、key/value配列の`binding_values`を旧モデルが読む辞書へ変換します。既知のアンケート名とdisplay mode 1/2を対象にします。旧アプリの登録が不足する場合に、内蔵`T1PollingCardView`とlayout delegateを補います。

アンケートの作成には`POST https://caps.x.com/v2/cards/create.json`を使います。投票は`POST https://caps.x.com/v2/capi/passthrough/1`へ送ります。作成時は旧アプリが生成する`card_data`をformに保持します。投票formのfieldは次のとおりです。各キーと値はURLエンコードします。

|field|内容|
|---|---|
|`twitter:string:card_uri`|対象の`card://<数値ID>`|
|`twitter:long:original_tweet_id`|投票対象の投稿ID|
|`twitter:string:response_card_name`|対象の既知poll名|
|`twitter:string:cards_platform`|Twitterアプリが指定した識別子|
|`twitter:string:selected_choice`|選択肢番号（1〜4）|

認証は同じアカウントの既存Cookie、対応する`x-csrf-token`、web用Bearer、メソッドとパスに対応した`x-client-transaction-id`です。パスとformのfield名は[twikitの公開実装](REFERENCES.md)を参照しました。投稿時には旧formの`card_uri`を同じ投稿のCreateTweet variablesへ引き継ぎます。選択肢と本文はアプリで指定した内容を保持し、1回の操作に対応するリクエストを送ります。

通常の`summary`と`summary_large_image`も旧cardへ変換します。内蔵カード登録機能とタイムライン内表示を有効にし、必要な登録だけを補います。既存のセンシティブ判定と非表示条件は保持します。

## 翻訳と引用

翻訳は現行Strato経路の応答を旧翻訳モデルへ変換します。旧`GET /1.1/translations/show.json?id=<ID>&dest=<言語>`を、次の経路へ変換します。翻訳先は`x-twitter-client-language`で指定し、同じアカウントの既存webセッションを使います。

```http
GET /i/api/1.1/strato/column/None/tweetId=<ID>,destinationLanguage=None,translationSource=Some(Google),feature=None,timeout=None,onlyCached=None/translation/service/translateTweet
Host: x.com
x-twitter-client-language: <LANGUAGE>
```

実装は[TranslationCompat.h](../src/TranslationCompat.h)にあります。取得済み投稿の表示用キャッシュはアカウントを区別し、全アカウント合計64件・10分です。走査は深さ35・4096要素までです。ホーム、検索、プロフィール、メディア、リスト、ブックマーク、投稿詳細の成功応答を対象にします。

TweetDetailの`legacy`がnullの場合に旧Tweet/User辞書を補い、引用を詳細画面にも渡します。別投稿へのURLはホストと数値status IDを検査します。正確なX/Twitterホストの場合だけ旧twitter.com形式へ補正します。写真と引用の同時表示には旧画面の制限が残ります。

## LivePipelineとDM

イベントは`GET https://api.x.com/live_pipeline/events`で受信します。購読更新は`POST https://api.x.com/1.1/live_pipeline/update_subscriptions`へ送ります。既存セッション、`LivePipeline-Session`、topic本文を保持します。

イベント受信は専用delegate sessionで行い、responseとdata chunkを呼び出し側のNSURLProtocolClientへ逐次渡します。フック前に保存したcompletion factoryをnil handlerで呼び、delegate deliveryを維持します。この呼び出しにより、公開selectorを再度呼ぶ再帰を避けています。`stopLoading`で停止します。

DMは一覧・履歴・送受信を実機で確認した経路を使います。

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

動画設定の取得には専用セッションを使い、公開Bearerとguest tokenで認証します。返された投稿URL、poster、動画のHTTPS配信元を照合します。`17.8M`のような省略表記は取得した形で表示します。

UI用処理は動画と投稿を対応づけ、必要になった時だけバックグラウンドで取得します。レコードは最大256件、同時に待機する取得は16件までです。取得成功値とguest tokenは900秒、失敗後の再試行待ちは120秒で、429応答後も120秒待ちます。

一覧・詳細・全画面プレイヤーは異なる表示経路を使います。実際のplayerへ動画の対応を引き継ぎ、取得した省略表記を旧ローカライズで表示する処理を追加しています。既存の有効な数値、広告の表示条件、nilによる表示無効を保持します。旧設定の表示閾値には省略表記から分かる保守的な下限だけを使います。既存の有効な数値を優先します。UI契約テストとTwitter本体での表示を確認しています。プレイヤーごとの表示条件は追加テストの対象です。

## 静的解析一覧

[API-INVENTORY.md](API-INVENTORY.md)はrequestクラス候補の一覧です。abstract基底、呼び出し元がパスを渡すrequest、OAuth・CAPI・CDN等の別baseも含みます。base enumの対応は[api-base-urls.json](api-base-urls.json)にあります。各機能の検証範囲は[互換性と動作環境](REMAINING.md)を参照してください。
