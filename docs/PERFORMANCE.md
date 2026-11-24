# タイムライン読み込み時間

0.3.7+shima.31でNSURLSession完了の前後をmonotonic clockで計測しました。

|実測1回|待機ms|追加モジュールms|元のcompletion ms|
|---|---:|---:|---:|
|HomeTimeline|1389|395|187|
|ListLatestTweetsTimeline|1771|366|1|
|ListMembers|1693|26|2|

待機にはタスク作成からresumeまでの時間、ネットワーク、サーバー、キュー待ちが含まれます。純粋なサーバー処理時間ではありません。元completionの計測も、その後の非同期描画完了までは含みません。オリジナル同条件との比較はまだ実施していません。

原因候補として、追加モジュールが同じJSONを複数回解析し、全階層を動画schema診断とcache補完のために走査していたことを確認しました。shima.32ではJSONを1回の解析結果で共有し、schema全走査を通常経路から削除、動画countのcacheが空なら補完走査を省略します。404/403と分かった診断リクエストも再実行しません。軽量化後の同条件計測は実機確認待ちです。

`timing op=... wait_ms=... adapter_ms=... caller_ms=...`だけをログに残します。投稿本文・アカウントID・Cookie・cursorを時間計測ログへ書きません。
