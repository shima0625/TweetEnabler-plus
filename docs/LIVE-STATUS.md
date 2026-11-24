# 最近の実機API応答

取得できたログ範囲内の最後の起動（0.3.7+shima.58）以降だけを集計。以前の版・起動は混ぜていません。追加のAPI呼び出しは行っていません。HTTP/API成功は画面・書き込み保存の検証と別です。304はキャッシュ再検証応答として分け、内容表示の成功とは数えません。パスはログ側で識別子を伏せた表現です。同じ伏せ字のパスに複数APIが集約される場合があります。

|経路|ログ上のパス|成功応答|304応答|失敗応答|最後の応答|
|---|---|---:|---:|---:|---|
|AccountREST|`/1.1/account/update_profile_banner.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|AccountREST|`/1.1/account/update_profile_image.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|AccountSettingsClientWeb|`/1.1/account/settings.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|DirectMessage|`/1.1/dm/user_updates.json`|2|0|0|HTTP 200, API errors 0, transport 0|
|FriendshipREST|`/1.1/friendships/incoming.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|FriendshipREST|`/1.1/friendships/list.json`|7|0|0|HTTP 200, API errors 0, transport 0|
|GuideWeb|`/i/api/2/guide.json`|2|0|0|HTTP 200, API errors 0, transport 0|
|HomeTimelineWeb|`/i/api/:segment/:segment/:segment`|2|0|0|HTTP 200, API errors 0, transport 0|
|LegacyListMembers|`/:segment/:segment/:segment`|1|0|0|HTTP 200, API errors 0, transport 0|
|LegacyListTimeline|`/:segment/:segment/:segment`|4|0|0|HTTP 200, API errors 0, transport 0|
|LivePipelineClientWeb|`/1.1/live_pipeline/update_subscriptions`|19|0|0|HTTP 200, API errors 0, transport 0|
|NotificationsREST|`/1.1/notifications/application_state/set_current_user.json`|2|0|0|HTTP 200, API errors 0, transport 0|
|NotificationsREST|`/1.1/notifications/settings/checkin.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|NotificationsREST|`/2/notifications/all.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|PollCAPIClientWeb|`/v2/capi/passthrough/1`|6|0|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/jot/client_event`|15|0|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/jot/t`|2|0|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/search/typeahead.json`|2|0|0|HTTP 200, API errors 0, transport 0|
|REST2|`/2/:segment/badge_count.json`|16|0|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/help/settings.json`|0|3|0|HTTP 304, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/lists/ownerships.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/lists/subscribers.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/lists/subscriptions.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/traffic/map.json`|1|0|0|HTTP 200, API errors 0, transport 0|
|TweetDetail|`/:segment/:segment/:segment`|2|0|0|HTTP 200, API errors 0, transport 0|
|UserByRestId|`/:segment/:segment/:segment`|7|0|0|HTTP 200, API errors 0, transport 0|
|UserTweets|`/:segment/:segment/:segment`|3|0|0|HTTP 200, API errors 0, transport 0|
|UsersREST|`/1.1/mutes/users/ids.json`|3|0|0|HTTP 200, API errors 0, transport 0|
|UsersREST|`/1.1/users/recommendations.json`|2|0|0|HTTP 200, API errors 0, transport 0|

前版の404/403はこの表に混ぜません。動画再生回数など、追加診断を停止している未修復機能はこの表に現れないことがあります。[残る問題](REMAINING.md)も参照してください。
