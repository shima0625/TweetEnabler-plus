# 参考実装・一次資料

各実装の通信先・パラメーター・モデル変換を比較しました。コードを移植した部分の著作権表示と許諾文は、[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)に記載しています。

|出典|参照箇所・用途|
|---|---|
|[元TweetEnablerの配布説明](https://cydia.himais0giiiin.com/depictions/com.himais0giiiin.twenabler.html)|対象バージョン、作者、MIT表記、元GitHubへの案内|
|[元GitHubの案内先](https://github.com/himais0giiiin/TweetEnabler)|配布説明の参照先。公開ソースを取得できた前提にはしない|
|[NeoFreeBird WebCreateTweet](https://github.com/NeoFreeBird/app/blob/af737e70cbcb0acec28b169f874ec2cbf13434ca/src/Hooks/WebCreateTweet/WebCreateTweet.m)|公開native-client Bearerとweb認証の組み合わせの調査|
|[twikit v11 client](https://github.com/d60/twikit/blob/main/twikit/client/v11.py)|guideの現行パラメーター、トレンド候補の調査|
|[twscrape api.py](https://github.com/vladkens/twscrape/blob/main/twscrape/api.py)|ListLatestTweetsTimeline、ListMembersのqueryId、variables、Boolean features|
|[twscrape utils.py](https://github.com/vladkens/twscrape/blob/main/twscrape/utils.py)|現行Tweet/Userのlegacy=null、top-level/core/avatar等へのfield移動|
|[twscrape models.py](https://github.com/vladkens/twscrape/blob/main/twscrape/models.py)|動画mediaStats.viewCountと投稿viewCountの区別。現行応答で値が欠ける条件は別途確認|
|[XClientTransaction](https://github.com/iSarabjitDhiman/XClientTransaction)|公開client headerのメソッド/パス・時刻・公開素材・SHA256による構成の比較。作者MIT licenseを同梱|
|[twikit v11.py](https://github.com/d60/twikit/blob/main/twikit/client/v11.py)|caps.x.comのアンケート作成・投票パスとformのfield名|
|[twikit tweet.py](https://github.com/d60/twikit/blob/main/twikit/tweet.py)|note_tweetの全文とentity_setの配置、短縮されたlegacy本文との区別|
|[Greasy ForkのWeb操作参考実装](https://greasyfork.org/en/scripts/535799-%E9%A1%B5%E5%86%85%E5%BC%B9%E7%AA%97%E6%89%93%E5%BC%80%E6%96%B0%E5%B8%96/code)|translateTweet内の現行X Strato翻訳path、翻訳先header、応答のtranslation fieldを参照。コード全体は組み込まない|
|[mautrix/twitter endpoints.go](https://github.com/mautrix/twitter/blob/main/pkg/twittermeow/data/endpoints/endpoints.go)|LivePipelineのroot event pathとv1.1 subscription path、現在のDM endpoint群|
|[swift-x-metadata XMetadata.swift](https://github.com/arraypress/swift-x-metadata/blob/86a30758924e47b04dd5050738a8d87ee177f0eb/Sources/XMetadata/XMetadata.swift)|guest activation、公開動画設定、`track.viewCount`の取得方法を参照。該当経路の呼び出しと動画との照合は独自のObjective-C実装|
|[X API data dictionary](https://docs.x.com/x-api/fundamentals/data-dictionary)|media.public_metricsと動画view_countの定義|
|[X Get Post by ID](https://docs.x.com/x-api/posts/get-post-by-id)|media expansion/field指定の公式仕様|

リスト定数の取得元URL・取得内容SHA256は[list-spec-provenance.json](list-spec-provenance.json)に保存しています。mainへのリンクは変更され得るため、SHA256と実機結果を併記します。API成功は参考実装の存在だけでは判断せず、端末上のstatus/API errors/shape/UIで確認します。

ブックマークは[twscrape API._gql_entries/_get_cursor](https://github.com/vladkens/twscrape/blob/840a475944e19d3bfccff1d4a5ec0e3a723b0c61/twscrape/api.py)をObjective-Cへ移植しています。MITの著作権表示・許諾文は[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)、コミットと取得内容のSHA256は[bookmark-reference-provenance.json](bookmark-reference-provenance.json)に保持しています。[twikit get_bookmarks](https://github.com/d60/twikit/blob/main/twikit/client/client.py)でも、返された順に投稿を追加し、取得不能項目を飛ばしつつ実際のnext cursorを使う点を照合しました。旧URT画面向けのsortIndex引き継ぎ部分はこのモジュールの互換処理であり、twikitのUIを丸ごと移植したものではありません。

Twitter 7.29.1、Twitter 9.67、X 12.46は、利用者が提供したアプリからrequestクラス、HTTP method、baseURL、endpoint文字列、モデルが読むfieldを比較しました。解析したアプリ本体は公開対象に含めていません。

HeaderRuntimeにはBabel、core-js、regenerator-runtime、js-sha256、web-animations-js等を同梱しています。バージョン、SHA256、ライセンス一覧は[manifest.json](../HeaderRuntime/manifest.json)を参照してください。公開client headerに関する第三者資料のライセンスも同ディレクトリに保持しています。
