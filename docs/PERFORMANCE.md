# タイムライン読み込み時間

0.3.7+shima.31でNSURLSession完了の前後をmonotonic clockで計測しました。

|実測1回|待機ms|追加モジュールms|元のcompletion ms|
|---|---:|---:|---:|
|HomeTimeline|1389|395|187|
|ListLatestTweetsTimeline|1771|366|1|
|ListMembers|1693|26|2|

待機にはタスク作成からresumeまでの時間、ネットワーク、サーバー、キュー待ちが含まれます。純粋なサーバー処理時間ではありません。元completionの計測も、その後の非同期描画完了までは含みません。オリジナル同条件との比較はまだ実施していません。

追加モジュールが同じJSONを複数回解析し、全階層を動画schema診断とcache補完のために走査していたことを確認しました。shima.32ではJSONを1回の解析結果で共有し、schema全走査を通常経路から削除、動画countのcacheが空なら補完走査を省略します。404/403と分かった診断リクエストも再実行しません。

shima.32の実機結果:

|実測|待機ms|追加モジュールms|元のcompletion ms|
|---|---:|---:|---:|
|HomeTimeline|1238|28|66|
|ListLatestTweetsTimeline (96件)|769|117|1|
|ListLatestTweetsTimeline (101件)|699|110|1|
|ListLatestTweetsTimeline (96件)|711|132|1|
|ListMembers (20件)|352|15|1|

ユーザーからリストの投稿・メンバー表示復旧を確認済み。ホーム追加処理の単発比較では395→28ms。通信条件やJSONサイズは固定していないため、全体の改善率や純粋なオリジナル比とは扱いません。

`timing op=... wait_ms=... adapter_ms=... caller_ms=...`だけをログに残します。投稿本文・アカウントID・Cookie・cursorを時間計測ログへ書きません。

## 元web経路との比較

.34では通常のnativeホーム応答の後で、同じ元webリクエストを最大3回だけ読み取りました。画面のデータは置換していません。

|回|native待機ms|元web読取ms|
|---|---:|---:|
|1|738|954|
|2|1833|1633|
|3|1212|641|

順番、ネットワーク、タイムライン更新内容が同一ではないため、厳密なベンチマークではありません。nativeの一貫した優位は確認できず、ユーザーは「めちゃ遅い」と報告しています。.35では追加比較通信を停止し、HomeTimeline/HomeLatestTimelineだけを元webホスト・元Bearerへ戻します。取得後のmain queueへのdispatch待ちも`ui-queue ... after_response_ms`で計測します。この値も描画完了そのものではありません。
