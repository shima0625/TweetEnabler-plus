# 非公開APIの互換処理

2026-11-26時点の解析記録です。過去の版の記述も残しています。現在の対応状況は[残る問題と検証条件](REMAINING.md)を参照してください。公開の安定API仕様ではありません。以下は既にアプリ内で認証された自分のセッションの通常リクエストを変換する形式です。認証情報は端末のアプリ内に保持します。

## 共通の経路

通常のAPI補正は`X-TweetEnabler-Internal: 1`、既存の非空`auth_token` Cookie、HTTPS、許可したXホストがそろうリクエストだけを扱います。ログイン・OAuth認証フロー・無関係の外部ホストは変更しません。cards・LivePipeline・翻訳の明示した旧OAuth経路では、後述する同一session照合でweb認証に変換します。Cookie、CSRF、本文、HTTPメソッド、タイムアウト、キャッシュ設定、元のNSURLSessionタスクを保持し、書き込みを自動再試行しません。

|リクエスト|変換先/扱い|
|---|---|
|`/i/api/graphql/<queryId>/<operation>`|`https://api.x.com/graphql/<queryId>/<operation>`、既存のnative-client公開Bearer|
|HomeTimeline / HomeLatestTimeline|.35では元`x.com/i/api/graphql/...`とweb Bearerを保持。通信経路を維持。.67のスクロール対策は[計測記録](PERFORMANCE.md)を参照|
|解析対象REST v1.1|`https://api.x.com/1.1/<path>`、元web Bearer、同じセッション、通常のメソッド/パス別client header|
|メディアアップロード|`https://upload.x.com/1.1/media/...`。元の段階・本文を保持|
|ガイド/トレンド|成功した元`https://x.com/i/api/2/guide.json`とweb Bearerを保持|

Bearerはクライアント識別用の公開値であり、ユーザーの認証の代わりにはなりません。通常client headerのpublic bootstrapはアカウントCookieを渡さない別セッションで公開ページを読み、旧WebKit上で公開生成処理を初期化します。以後はキャッシュした公開素材からnativeコードでメソッド/パス別に計算します。プロファイル保存は初期化完了を待ちますが、保存そのものはユーザー操作の1回だけです。

## GraphQLでリストを読む

旧`GET /1.1/lists/statuses.json?list_id=<LIST_ID>&count=20`は404/code34を返しました。次の現行読み取りへの置き換えを実装しています。

```http
GET /graphql/UMc_lPEeKz_WiKSY8ZT7yw/ListLatestTweetsTimeline?variables=<URLENCODED_JSON>&features=<URLENCODED_JSON>&fieldToggles=<URLENCODED_JSON>
Host: api.x.com
```

`variables`は`{"listId":"<LIST_ID>","count":20}`、続きがあれば`cursor`を追加します。`fieldToggles`は`{"withArticleRichContentState":false}`。`features`は[ListCompatSpec.h](../ListCompatSpec.h)のBoolean表です。ID/flagsはtwscrapeの公開実装から得たseedで、実サーバーでHTTP200と投稿を含むJSONを確認しました。queryIdや必須flagsは今後変わり得ます。

メンバーは同じ変数形式で`GET /graphql/vgA6FHTOKJQ1rJ7iiHc0xw/ListMembers`。取得200を確認しています。

応答は`data.list`配下のtimeline instructionsから順に読みます。entry内のitemContentを処理し、引用元やリツイート元を独立した一覧行として二重に追加しません。Tweet/Userの`legacy`がnullの場合は、実際のtop-level/core/avatar等から旧モデルを組み立てます。IDしかない参照・利用不能オブジェクトは行にしません。

旧投稿一覧は配列、メンバー一覧は`users`とnumeric cursorの辞書へ変換します。GraphQLのopaque cursorはsession/list/kind別に保持し、旧max_id/数値cursorに対応づけます。最大256件・1時間。.36から再起動時の継続用にアプリのCaches内`TEListPagination-v1.plist`へ保存します。sessionはtokenのSHA256で区別し、CookieやCSRFの実値はこのファイルに保存しません。ファイル権限は0600です。未知の続き位置は先頭ページにすり替えません。現時点ではcompletion-handler版GETのみ変換し、delegate版へ生GraphQLを返しません。

## リスト内の長文・利用不能な項目

.49/.50は`note_tweet.note_tweet_results.result.text`が非空文字列の場合、リスト用旧モデルのtext/full_textをその全文にし、display_text_rangeをNSStringのUTF16長で設定します。専用entity_setにあるurls/hashtags/symbols/user_mentionsを使い、既存media情報は保持します。noteがない・null・空の場合は元の本文を残します。取得flagsは元からlongform対応が有効でしたが、独自のリスト変換にこの処理がありませんでした。引用・リツイートの子投稿にも同じ変換が適用されます。リッチテキスト装飾や新しい編集UIの実装ではありません。

この構造は元TweetEnablerの通常投稿変換と[twikit Tweet.full_text](https://github.com/d60/twikit/blob/main/twikit/tweet.py)でも確認しました。.50ではdata/entries/tweet_results/user_resultsがnullの場合を型確認し、利用不能な行は飛ばして残りを変換します。flat形式に実際に含まれるpossibly_sensitive/withheld属性も旧モデルへ保持します。913件の実機mock試験を通過しましたが、リスト内の実際の長文の表示は利用者確認待ちです。

## リストの画像がpic.x.com文字列になる問題

元TweetEnablerの通常投稿変換はentities/extended_entitiesに対し、内部helper（arm64の0x1eb04）でpic.x.comをpic.twitter.comへ補正しています。独自のリスト変換にはこの補正がなく、利用者は通常タイムラインと詳細画面では画像が出る一方、リストの行ではpic.x.com文字列だけになると報告しました。

.51はリストのentities/extended_entities内のdisplay_url/expanded_url/urlだけを、正確なpic.x.comホストに限り旧ドメインへ変換します。本文・pbs.twimg.com画像配信URL・media indices・video_infoは保持し、未知のホストや似たドメインは変えません。引用・リツイートも同じ再帰変換を通ります。元helperのアドレスを直接呼び出す実装ではありません。917件の実機mock試験通過、リスト画面での画像復旧は確認待ちです。

## アンケートの作成・投票

送信先は`https://caps.x.com/v2/cards/create.json`と`https://caps.x.com/v2/capi/passthrough/1`。旧caps.twitter.comからホストを補正します。投票の`twitter:string:card_uri`、`twitter:long:original_tweet_id`、`twitter:string:response_card_name`、`twitter:string:cards_platform`、`twitter:string:selected_choice`は旧アプリの解析と現行twikit実装で一致します。本文・選択値は変更しません。

既に内部web認証が付いていれば同じsessionを保持します。旧OAuth形式の場合は、旧リクエストのtokenと、実際の内部Xリクエストで使われたCookie tokenが一致する場合だけ変換します。対応sessionはプロセス内に最大16件・1時間で保持し、照合キーはSHA256です。Cookie/CSRFはこの照合cacheから外部サービスやファイルに出しません。該当sessionがなければ別アカウントの認証へフォールバックしません。利用者が押した操作の1タスクだけを変換し、投票/投稿を自動開始しません。

.45で手動投票POSTのHTTP200、必要5項目の存在、応答selected_choiceと送信値の一致を確認し、利用者も開き直し後の反映を確認しました。ログは各条件の真偽だけで、番号・投稿ID・本文を含みません。cards_platformは旧iPhone形式のままで成功しました。.45は診断追加であり、前回の未保存報告の原因が修正された証拠にはしません。

## LivePipeline

現行mautrix/twitterの実装では、イベント取得が`GET https://api.x.com/live_pipeline/events`、購読更新が`POST https://api.x.com/1.1/live_pipeline/update_subscriptions`です。旧`/i/api/1.1/live_pipeline/...`を補正し、既存web Bearer、Cookie、CSRF、`LivePipeline-Session`、topic本文を保持します。public headerの準備ができていれば正しいメソッド/パスで付けます。

.36ではGET200が約125秒後に終了してから購読POSTが400/code392、エラー語にsessionがあることを確認しました。元`TETweetProtocol`は非internalなリクエストを中継するため、.38では同一accountのsessionが確認できたraw OAuthリクエストを中継前に補正し、`X-TweetEnabler-Internal: 1`を付けます。元のNSURLSession delegate taskを保持し、ストリームをcompletion-handler taskへ置き換えません。`TLPEventStreamConnection`と`TLPNetworkManager`の既存イベントを観測し、session IDやtopic IDを記録せず接続・成功/失敗件数だけを確認します。当時の購読成功は未確認でした。.40以降の結果は後述します。

.39から元URLProtocolの中継がcompletion-handlerでストリームを終了時まで溜める場合に、イベント取得だけを専用delegate sessionへ分けます。responseと各data chunkを元NSURLProtocolClientへ逐次渡し、元のstopLoadingで停止します。普通のJSON応答は従来どおりです。認証情報は既存リクエスト内に留まり、購読本文やセッションIDはログに出しません。.39のdelegate factoryは元tweakがpublic completion selectorを再呼出しするため再帰しました。.40は保存したcompletion factoryをnil handlerで呼び、delegate deliveryを保ちます。実機でstream HTTP200と購読6件/error0、その後の起動でも1件/error0を確認しました。

## 通常リンクカードと旧登録機能

.46は`summary`/`summary_large_image`もGraphQLのcard.legacyから旧投稿のlegacy.cardへ渡します。binding_valuesを辞書化し、タイトル・URL・画像の値を変更しません。未知のカード形式は補正対象外です。

提供アプリの`TFNTwitterAccount.isCardsRegistryEnabled`は`T1FeatureSwitchCardRegistryEnabledKey`のboolを読みます。`T1CardRegistry`のview・layout取得もこの値で停止するため、既存クラスがある環境で旧登録機能を有効にします。個別カードの登録・整合性・表示設定は元アプリに残しています。アンケートの登録欠落には.44の限定fallbackも残しています。通常リンクは.46で詳細画面、.47でタイムライン内の表示を利用者が確認しました。

.47では`T1StatusTableRowAdapter`が`isCardsForwardEverywhereEnabled`を読んで表示optionsの0x800を設定することを逆解析で確認し、その既存機能を有効にしました。layout側はこのbitからdisplay mode 2を選びます。summary系の登録欠落には内蔵`T1WebCardView`と`T1WebCardViewLayoutDelegate`をmode 1/2にだけ補います。元のセンシティブ判定やsuggests moduleの非表示判定は保持します。実機ログでもinline_option=1/has_card=1と利用者の表示確認が揃いました。

投票後の取得ログには約15秒間隔のCAPI GETがあります。利用者はアプリ内とWebの両方で約13秒の反映遅延を報告しています。今回の投票POSTは328ms、同じ秒にvote-response通知とモデル更新処理が完了しました。次のGETは6秒後で、13秒をそのまま周期取得の待ち時間とは断定できません。モデル更新のchanged=0は変更検出なしを示し、保存失敗という意味ではありません。

.48はsetVoteIndexの呼び出し時と完了時、投票POSTのNSURLSessionタスク作成時、互換処理完了を記録します。これにより送信開始までの待ち時間と送信後の反映を分けます。選んだ番号・文面は記録しません。再取得間隔変更・追加投票・自動再送は行いません。

.48の次の手動試験では選択処理19ms、送信準備4ms、POST応答412msでした。選択と送信は同じ秒に始まり、応答直後にvote-responseを受信し、応答selected_choiceも送信値と一致しました。利用者も今回は速くなったと報告しています。約13秒の遅延はこの試験では再現せず、.48は計測のみなので恒久的に直ったとは扱いません。

.37のアンケート表示補正はGraphQLの`card.legacy`を投稿の`legacy.card`へ移し、`binding_values`のkey/value配列を旧モデルの辞書に変換します。`TFNTwitterCanonicalStatus`が`card`を読むこと、`TFNTwitterCardData`がname/url/binding_valuesを読むことは提供アプリの逆解析で確認しました。実際の応答では2件を変換しましたが、利用者の選択肢表示は改善していないため、.38でfocal postと引用/返信元を区別し、nativeモデルの受理を診断しています。

## アンケート投稿

元tweakの旧`statuses/update.json`からCreateTweetへの変換には`card_uri`の引き継ぎがありません。.39はアプリが選択した`card://<digits>`を旧formからNSURLProtocol propertyへ保持し、同じ投稿のGraphQL variablesに欠けている場合だけ追加します。本文・media・選択したカードを保持し、新規投稿や再送を自動実行しません。現行形式の参考は[twikitのCreateTweet](https://github.com/d60/twikit/blob/main/twikit/client/gql.py)です。.45で利用者による作成時にcards/createとCreateTweetの両方が200/API errors 0、投稿応答内のアンケートcardを確認しました。

表示調査では既知の公開済み・終了済みアンケートだけを対象とする画面診断があります。対象status ID、前面の詳細controller、非編集中という条件を満たす場合だけ、controllerの画像をアプリcacheへ保存します。画像はソース公開対象に含めません。

.42ではアンケートのprimaryCardTypeとcardTypeがともに27、整合性結果0（成功）なのに`T1CardRegistry`の登録判定がfalseでした。.44は既存登録がない既知のpoll名・display mode 1/2だけに、内蔵`T1PollingCardView`と`T1PollingCardViewLayoutDelegate.sharedLayoutDelegate`を補います。他のカード、成人向け表示設定、選択肢や得票数は変更しません。既知の終了済み公開アンケートでYes/No、57%/43%、総投票数の実画面表示を確認しました。

.43のパッケージはarmv7のCGRectZeroリンク失敗後に古い.42ライブラリを梱包していました。.44でCGRectMakeへ修正し、各architectureとuniversalバイナリにVERSIONの文字列がない場合にローカル梱包を停止するチェックを追加しました。

## プロフィール、保存検索、関係、通知

`POST /1.1/account/update_profile.json`は元web Bearer/APIホスト/通常client headerで実際に2回の保存と反映を確認しました。本文は変更せず、アプリが送る選択内容を保持します。

保存検索の`GET /1.1/saved_searches/list.json`はnative Bearerでは404、元web Bearerと通常headerの組で200/配列を確認しました。

blocks/list、blocks/ids、mutes/users/list、mutes/users/ids、friends/list、followers/list、lists/ownerships、lists/memberships、lists/subscriptionsの9 GETは200と旧互換shapeを確認しました。個別の書き込み成功をこの結果から推定しません。既存のDM/通知/動作済みnative経路は保持しています。

## 検索

旧タブの`result_filter`を優先し、People/Photos/Videosへ変換します。Top/Latestは元の対応を維持します。Newsは`filter:links`、Liveは放送URLでの検索に近似しています。現在の専用ニュース/ライブの意味と一致する保証はありません。

## リストのページ送り（.56/.58）

初期の変換はGraphQL応答の末尾だけにcursorを対応付けていました。.56はinclude_rts=falseで末尾を除外する場合に対応しましたが、利用者の実画面では続きが表示されず、.57のログでも最初の106件は200、その後は旧lists/statuses.jsonに戻って404/code34でした。この修正だけでは不十分でした。

Twitter 7.29.1本体のTFNTwitterListStream protected_loadOlderWithSource:（0xe81a9c）はoldestStatusIDをmaxIDへ渡します。TFNTwitterConcreteStatusesStream oldestStatus（0xe3ebbc）はfilteredStatusesからdummy/promoted/popularを除外し、date比較で最古を選びます。したがってJSON配列の末尾と一致するとは限りません。

.58はページ内で実際に返したroot投稿IDとID−1を、そのページのBottom cursorへ対応付けます。未取得のIDにはcursorを推測しません。本文・ID・取得順序・追加通信・自動再送は変更しません。キャッシュは256件・1時間・アカウント/リスト/種類の分離を維持し、容量超過で全消去せず古い1件ずつを除外します。ページ単位でまとめて保存します。診断はcursor一致の有無と件数だけを記録し、ID・cursor値はログに出しません。

.56のフィルター条件は修正前のmock失敗を確認済み。.58では配列末尾と最古投稿が異なるページ・容量超過も含め945項目が通りました。利用者が.58で続きの表示を確認し、ログもcursor一致で3回ともHTTP200/API errors 0、75/68/81件の変換を確認しました。更新/since_idとの併用や期限切れ後の再開は別途未確認です。

## 翻訳・詳細表示の引用

.52は旧`GET /1.1/translations/show.json`（または`/i/api/1.1/...`）を同じaccountの既存web sessionで`https://api.x.com/1.1/translations/show.json`へ送ります。ID・翻訳先言語のqueryは変更せず、第三者の翻訳サービスへ本文を送りません。通信結果を確認するための経路であり、現サーバーでの翻訳復旧は未確認です。

実機では旧翻訳経路が404/空bodyでした。.53は[現行Web実装の参考コード](https://greasyfork.org/en/scripts/535799-%E9%A1%B5%E5%86%85%E5%BC%B9%E7%AA%97%E6%89%93%E5%BC%80%E6%96%B0%E5%B8%96/code)にある`/i/api/1.1/strato/column/None/tweetId=<ID>,destinationLanguage=None,translationSource=Some(Google),feature=None,timeout=None,onlyCached=None/translation/service/translateTweet`へ置き換え、翻訳先は元destを`x-twitter-client-language`へ渡します。旧APIへの自動再試行や複数経路の同時実行はしません。

旧ビルダーはTFNTwitterStatusを作るため、Stratoのtranslation文字列を、実際に取得した同じ投稿・authorの旧辞書と組み合わせます。.53では直前のTweetDetailだけを対象に、最大16件を保持していました。元投稿のcacheはaccount tokenのSHA256と投稿IDで区別し、プロセス内だけ・10分です。認証情報や本文をファイルへ保存しません。別accountのcacheやFailed応答は使わず、元本文を翻訳文として返しません。翻訳文の古いentity offsetを流用しません。アプリから外部翻訳APIへ本文を直接送る処理はありません。.53の翻訳表示は利用者が確認しました。

.57は成功したホーム・検索・プロフィール投稿・メディア・リスト・詳細の既存応答からも、本物のTweet/authorを翻訳用に保持します。詳細取得に先行して翻訳する条件を補うもので、投稿取得の追加通信や翻訳の自動再送はしません。走査は深さ35・4096要素まで、cacheは全account合計64件・10分に制限し、満杯時は期限の古い1件から除外します。詳細の対象投稿は走査後に優先して保持します。APIエラー応答は保持しません。940項目の実機mock試験で、詳細未取得の翻訳データ変換・account分離・容量・期限を確認しました。この追加条件の実画面表示は未確認です。

.52の試験でnative引用リツイートは詳細画面にも出ると利用者確認があり、別投稿URLの埋め込みとは区別しました。.53はentities等のURLメタデータで、正確なx.com系hostと数値status IDの投稿URLだけを旧twitter.com形式へ補正します。本文や外部サイトURLはそのままです。URLだけが変わる場合もcompletionへ反映する試験を追加しました。この時点ではhost補正後も表示されず、後述の実例調査で旧レイアウトの制限を確認しました。

引用がタイムラインで見え、詳細で消えるという報告を受け、TweetDetailでlegacy=nullのTweet/Userを旧辞書へ補います。既存legacyがある結果はそのままにし、TweetWithVisibilityResultsの構造や利用不能状態を変更しません。引用元IDや本文をログに出さず、focal postの引用データ有無、native quoteモデル有無、詳細optionsの引用フラグを観測します。native引用リツイートの詳細表示は利用者確認済みです。別投稿URLの埋め込みは別件として切り分けます。

.53の翻訳は2回ともHTTP200/API errors 0、旧モデル変換成功（217ms/326ms）、利用者も画面表示を確認しました。提示された公開投稿の調査では、写真と実際の引用データが応答に含まれていました。Twitter 7.29.1のattachment選択は自分の写真を優先し、secondary quoteはGIFなどの限定条件でのみ使う実装です。この実例は引用APIの取得失敗ではなく、通常写真＋引用の同時表示の制限として整理します。すべての過去バージョンで表示不能だったという結論ではありません。利用者が表示拡張を希望しなかったため、未検証の.55拡張を外し、端末は既存の.53へ戻しました。

## ブックマークの古い項目（.59診断）

旧アプリでは8月9日以前が表示されず、同じaccountの現行X/Webでは表示されると利用者確認があります。日付上限という仕様とは扱いません。直近5回のBookmarksはHTTP200/API errors 0でしたが、これだけではページ送りの終端を判定できません。.59は既存応答のinstructions/entries件数、利用可能Tweet件数、Bottom cursorの有無、入力cursorから進んだかだけを記録します。投稿本文・ID・cursor値を記録せず、追加の比較通信もしません。949項目のmock試験通過。修正版ではなく、停止箇所を絞る診断です。

.59の利用者再現では、最初の4ページは20投稿、最後は19投稿＋取得不能1件でした。全ページに入力から進んだBottom cursorがあり、最後もHTTP200/API errors 0です。その後の取得要求は出ていません。取得不能1件が直接の原因とは未確定です。

.60はT1TwitterCS2URTTimelineResponseBuilderのmodelObjectWithJSONData:headerFields:error:を型と引数数の確認後に観測し、Bookmarks応答後5秒以内の読み取りについて変換後JSONのcursor件数・bottom件数・stopOnEmptyResponse件数だけを記録します。近接した別の読み取りが混ざる可能性があるため、nearby_readとして記録し、この観測だけでBookmarksとの対応を断定しません。引数・戻り値・エラーを変更せず、投稿内容・ID・cursor値は記録しません。951項目のmock試験通過。表示の修正はまだ行っていません。

## プロフィール画像・ヘッダーの確認（.58）

利用者が自分で選択した画像をそれぞれ保存し、開き直したプロフィールへの反映を確認しました。update_profile_image.json / update_profile_banner.jsonはそれぞれPOST HTTP200/API errors 0です。既存のnative経路を保持し、今回の確認に伴う経路変更・自動保存・自動再送は行っていません。画像形式やサイズの全条件を検証したという意味ではありません。

## 動画再生回数

旧モデルが読むのは`ext.mediaStats.r.ok.viewCount`です。現在取得できたGraphQLではこの値がなく、旧`statuses/show`のquery形式・path形式はともに404でした。公式匿名embedは200ですが、調査した動画の`video.viewCount`は0しか返さず、真の再生回数として採用していません。

文書化された`GET /2/tweets/<id>?expansions=attachments.media_keys&tweet.fields=attachments&media.fields=media_key,type,preview_image_url,public_metrics`も調べましたが、現アプリのセッションでは403でした。この失敗経路の自動診断は停止しています。`media.public_metrics.view_count`と投稿の`impression_count`は別です。後者を再生回数として表示しません。

.33では現行`dQDdKtt882nl-Km98FJGSQ/TweetDetail`と現行flagsでも1回だけ読み取り、200/API errorsなし、video mediaStatsの実数値なしを確認しました。この追加診断も.34以降は自動実行を停止しています。動画countの表示は未修復です。

## クラス一覧の読み方

[API-INVENTORY.md](API-INVENTORY.md)は270 requestクラス候補の静的解析結果です。abstract基底、動的パス、OAuth/CAPI/CDN等の別baseも含みます。`base_url_enum`の根拠は[api-base-urls.json](api-base-urls.json)。通常RESTだけのtableは[rest-contract-coverage.json](rest-contract-coverage.json)。未解決パスや廃止サーバー機能を単なるホスト置換で復旧済みと扱いません。

## ブックマーク診断の続報

.60では対象ビルダーの観測が実際のブックマーク経路で発生せず、変換後カーソルの有無を判定できませんでした。.61はNSJSONSerializationの共通読み取り口で、Bookmarks応答後5秒以内かつ旧timeline/globalObjects構造の結果だけを観測します。結果やNSErrorはそのまま返します。別の近接読み取りが混ざる可能性は残るためnearby_readとして記録します。実フックを動かし結果保持・非再帰・解析エラー保持を確認した953項目の実機mock試験が通過しました。修復済みとは扱いません。

.61は変換済みJSONを記録できましたが全ページcursor 0と計数しました。投稿globalObjectsまで走査する実装のため、タイムラインへ到達する前に4096要素の上限へ達する可能性があり、カーソル消失の根拠にはしません。.62はtimelineだけを対象にし、走査残量と旧形式のbottom行数も記録します。5000要素の投稿データがあってもBottom cursorを検出する回帰試験を含め955項目が通過しました。古いブックマークの表示は未修復です。

.62では変換後も各ページに上下のcursorがあり、停止ページでもBottom cursorは残っていました。最後のページは19投稿＋取得不能1件で、その後の要求が出ませんでした。件数不足が旧クライアントの停止条件を引く仮説に対し、.63は内部のBookmarks GETだけ、variables.countが正確に20の場合に40へ変更します。セッション・実cursor・他のvariables/query・タイムアウト・実タスクを保持し、取得した投稿を間引かず、返った実Bottom cursorを使います。追加通信や自動再送は行いません。960項目の実機mock試験通過。大量の取得不能項目でも必ず続くという保証や、根本原因の確定ではなく、画面確認待ちの検証です。

.63は利用者が変化なしと確認。応答は40/40/39投稿で停止したため、20件未満による停止という仮説では説明できません。取得件数変更は.64で撤去しました。元tweakのentry converter 0x1acc8内、0x1b3d0から0x1b3e4では生成済み行数をcursor-%@-%luへ入れ、カーソル行IDを作っています。取得不能項目があると投稿行数が減り、このIDも変わります。

.64は共通のJSON読み取り処理に届く旧形式のうち、globalObjectsが辞書、timeline.idがBookmarks、addEntries内のoperation.cursorがBottomかつ実valueが非空、entryIdがcursor-bottom-系という条件だけで、entryIdをcursor-bottom-0へ一定化します。cursor.value、sortIndex、投稿・globalObjects・停止ポリシーには触れません。他タイムライン・不明形式はそのままです。実JSONフック経由の補正と保持を含め961項目のmock試験通過。行ID変動が今回の停止原因という点は画面確認待ちです。

## ブックマークの順序と重複（.65）

利用者は.64で古い項目が出る一方、順序変化と同じ投稿の繰り返しを確認しました。元の0x199e8変換は0x19b48付近で毎ページ同じ初期値から表示用sortIndexを作り、0x1b440以降で行ごとに減算しています。行IDだけではページ間の順序契約を直せませんでした。

.65はtwscrape API._gql_entries/_get_cursorをMIT表示付きで移植し、元の項目順と実Bottom cursorを基準にします。元応答の各投稿・カーソルのsortIndexを保持し、同じ読み取りcompletionの実行中だけスレッド内コンテキストへ渡します。元tweakが旧形式JSONをエンコードする際、Bookmarksの投稿ID集合とcursor.valueが一致する場合だけ本来のsortIndexを引き継ぎます。投稿・認証情報はログや別ファイルへ保存せず、別スレッド・別応答へ状態を持ち越しません。未知・不一致の形は変えません。

JSON読み込み時に無条件で行IDだけを変える.64の処理は撤去しました。対応する応答のエンコード時だけ下方向行IDも安定させます。初回ページでは7.29.1にも存在するURTTimelineClearCacheInstructionに対応するclearCache命令を先頭に置き、旧い誤った並びが残らないようにします。サーバー上の保存データや投稿を削除する処理ではありません。

976項目の実機mock試験で、参照実装の項目除外、取得不能項目、ページ間の実sortIndex、別応答の拒否、スレッド内スコープ、実際のJSONエンコード経路、初回更新の命令を確認しました。実画面の順序・重複の解消は別途確認が必要です。

.65導入後の実通信でも、初回と続き3回の計4ページでcontext_ready=1 / encoded=1 / source_order=1を確認しました。新しいクラッシュ記録はありません。これは処理の実経路への適用確認であり、UIの順序・重複解消確認ではありません。

.65について利用者が実画面の順序・同じ投稿の繰り返しとも「問題ありません」と確認しました。実通信への適用確認と合わせ、この報告条件の修復を確認済みとします。長期間の利用や保存内容の変更との併用まで全条件を確認したものではありません。

## 最新順ホーム・ブックマークの翻訳（.66）

TETranslationTimelineOperationにはHomeTimelineWebはありましたが、実際の最新順ホームのHomeLatestTimelineWebとBookmarksが含まれていませんでした。投稿詳細がまだ届いていない時に、この一覧の取得済み投稿を翻訳表示用に使えない条件を実際のObservedラッパーを通るmockで再現しました。.66はこの2経路を対象へ加えます。既存の64件・10分・account単位のcacheと、成功応答だけを使う条件を保持します。追加の取得通信・自動翻訳・自動再送は行いません。修正前の失敗、修正後980項目の実機mock試験通過と、別accountのcacheを使わないことを確認済み。この追加条件の画面表示は個別未確認です。
