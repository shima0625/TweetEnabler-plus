# 5.0.3 版への TE+ 修正の移植状況

7.29.1 版の通信部分にある修正を、5.0.3 版（`src/legacy5`）と照合した結果です。7.29.1 版の通信部分は、`src/TETransportNative.m` と、そこから読み込むファイルです。変換を担う共通部分（`src/standalone/`）は 5.0.3 版もそのまま使っているので、そこの修正は表に含めていません。

## 移植した修正

|修正|TE+ の場所|5.0.3 版での扱い|実機|
|---|---|---|---|
|ネイティブ経路（`api.x.com`、アプリ用の認証）|`NativeRequest`|`TE5NativeRoute`。リプライのエラー226 が止まった|確認済み|
|ホームは Web 経路のまま|`NativeRequest`|同じ扱い|確認済み|
|Brotli を受け取らない（gzip と deflate のみ）|`NativeRequest`|同じ扱い|確認済み|
|Web 用のヘッダー（Origin など）を外す|`NativeRequest`|同じ扱い|確認済み|
|REST の一覧に入ったリクエストは、Web の認証と `x-client-transaction-id` を付けて `api.x.com` へ|`TESignedAccountAPIRequest`、`TEUseWebRESTContract`|同じ一覧（`RESTContracts.h`）を使う|読み込みのみ確認|
|プロフィール更新・設定・保存した検索は Web の形を保つ|`TESignedAccountAPIRequest`|同じ扱い|未確認|
|会話の結果が平らな形で来たときの補完|`FlatResultsCompat.h`|`TweetDetail` の応答に適用|未確認|
|リストの読み込み|`ListCompat.h`|`te5_list` で使用|確認済み|
|リンクカード|`TEInjectPollCards`、カードの復元|カードをツイートに戻し、5.0.3 の `cards.summaries` に変換|確認済み|
|画像のアップロード（INIT・APPEND・FINALIZE）|`upload.x.com` への切り替え|同じ手順。APPEND は 16KB ずつ分けて送る|確認済み|
|CSRF の更新|共通部分と `LegacyProtocol.h`|`te5_refreshCSRF`|確認済み|

## 5.0.3 には不要な修正

|修正|理由|
|---|---|
|翻訳（`TranslationCompat.h`）|5.0.3 に翻訳の機能がない|
|アンケート（`PollCards.h`、`PollPosting.h` など）|5.0.3 にアンケートの表示と作成がない|
|ブックマーク（`Bookmark*.h`）|5.0.3 にブックマークがない|
|動画の再生回数と再生設定（`Video*.h`）|5.0.3 は動画を再生しない|
|LivePipeline（`LivePipeline*.h`、`StreamingRelay.h`）|7.29.1 のライブ配信用。5.0.3 には該当する画面がない|
|7.29.1 の画面の補正（`NativeUIFix.h`、`TextMeasureCompat.h`、`AutoplayCompat.h`）|7.29.1 の画面にだけ関係する|
|診断用の記録（`*Diagnostics.h`、`TimelineTiming.h`）|調査用。5.0.3 版は独自に計測を記録する|

## 5.0.3 版だけの対応

|内容|理由|
|---|---|
|X の応答（GraphQL）を、5.0.3 が読む v1 の形へ直接変換する（`T5Direct.h`）|7.29.1 用の 1.1 の形を経由すると、変換を2回することになる。直接変換にしたことで、iPhone 5 のホームでは変換の中心部分が約430ミリ秒から約155ミリ秒に減った。直接変換した結果は、ホーム・プロフィール・画像・会話の画面で、1.1 を経由した結果と一致した|
|話題別（ストーリー）を、トレンドと画像検索から作る|X に当時の `discovery.json` に当たる API がない|
|おすすめユーザーとそのカテゴリーを、X の「おすすめユーザー」画面（`ConnectTabTimeline`）から作る|`users/suggestions.json` は X で 404、`users/recommendations.json` はおよそ2回に1回 500 を返す|
|写真の情報（`entities.media`）を1件だけ残す|今の X は同じ位置の写真を枚数分返し、5.0.3 は詳細画面でクラッシュする|
|キーの順番をそろえて書き出す|5.0.3 は応答を先頭から順に読み、先に来たキーで意味が変わる|
|プッシュ通知の登録を、7.29.1 と同じ `notifications/settings/login.json` へ送る|5.0.3 の `account/push_destinations.json` は X にない。送る値（`client_application_id`、`env`、`protocol_version` など）は 7.29.1 の値に合わせた。端末の識別子は、実機の UDID の代わりに乱数で作った値を使う|
|X のプッシュ通知の中身を、5.0.3 が読む形（`A` と `loc-args`）へ書き換える|X の通知には 5.0.3 が通知の種類を判断するキーがなく、押しても何も開かない|
|画像の投稿とストリーミングを、アカウントの API ルートへ送る（`T5Accounts.m`）|5.0.3 は API ルートをアカウントごとに保存するが、この2つの送信先は固定している。TwitterBridge のアカウントで画像を投稿できるように、アカウントのサーバーへ送る。64KB 以上の画像は 16KB ずつ間隔を空けて送る。iOS 6 の TLS 1.2 対応では、大きなデータを一度に送ると失敗することがある|
|詳細画面で本文の文字装飾の範囲が本文より長いとき、装飾なしの本文を表示する|5.0.3 は範囲が本文を超えるとクラッシュする。起きたときはログに記録する|

## 計測（2026-12-25）

|端末|X の応答|通信|変換|アプリに渡す量|
|---|---|---|---|---|
|iPhone 5（iOS 6.1.4）|約1.2〜1.3MB|0.8〜2.0秒|0.44〜0.79秒|74〜136KB|
|iPhone 4S（iOS 6.1.3）|約1.2MB|0.9〜1.3秒|0.74〜0.90秒|最初の読み込みで約440KB|

どちらもホームの読み込みです。新しいツイートがないときに引っ張って更新しても、X から約1.2MB を取って変換します。取得する件数は 7.29.1 版と同じにしています。4S で使ったメモリは最大で約110MB で、クラッシュとメモリ不足による強制終了は記録されていません。
