# 最近の実機API応答

.45以降の利用者操作と通常バックグラウンド通信から集計。追加のAPI呼び出しは行っていません。HTTP/API成功は画面・書き込み保存の検証と別です。パスはログ側で識別子を伏せた表現です。同じ伏せ字のパスに複数APIが集約される場合があります。

|経路|ログ上のパス|成功応答|失敗応答|最後の応答|
|---|---|---:|---:|---|
|AccountSettingsClientWeb|`/1.1/account/settings.json`|6|0|HTTP 200, API errors 0, transport 0|
|AccountSettingsWeb|`/1.1/account/settings.json`|0|1|HTTP 404, API errors 1, transport 0|
|CreateTweet|`/:segment/:segment/:segment`|1|0|HTTP 200, API errors 0, transport 0|
|DirectMessage|`/1.1/dm/user_updates.json`|11|0|HTTP 200, API errors 0, transport 0|
|FavoriteTweet|`/:segment/:segment/:segment`|5|0|HTTP 200, API errors 0, transport 0|
|FriendshipREST|`/1.1/friendships/incoming.json`|4|0|HTTP 200, API errors 0, transport 0|
|FriendshipREST|`/1.1/friendships/list.json`|21|0|HTTP 200, API errors 0, transport 0|
|GuideWeb|`/i/api/2/guide.json`|8|0|HTTP 200, API errors 0, transport 0|
|HomeTimelineWeb|`/i/api/:segment/:segment/:segment`|13|0|HTTP 200, API errors 0, transport 0|
|LivePipelineClientWeb|`/1.1/live_pipeline/update_subscriptions`|74|1|HTTP 200, API errors 0, transport 0|
|NotificationsREST|`/1.1/notifications/application_state/set_current_user.json`|7|0|HTTP 200, API errors 0, transport 0|
|NotificationsREST|`/1.1/notifications/settings/checkin.json`|3|0|HTTP 200, API errors 0, transport 0|
|NotificationsREST|`/2/notifications/all.json`|7|0|HTTP 200, API errors 0, transport 0|
|PollCAPIClientWeb|`/v2/capi/passthrough/1`|57|0|HTTP 200, API errors 0, transport 0|
|PollCreateClientWeb|`/v2/cards/create.json`|1|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/blocks/ids.json`|1|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/friends/following/ids.json`|1|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/friends/following/list.json`|1|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/help/settings.json`|1|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/jot/client_event`|39|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/jot/t`|16|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/search/typeahead.json`|11|0|HTTP 200, API errors 0, transport 0|
|REST1|`/1.1/traffic/map.json`|1|0|HTTP 200, API errors 0, transport 0|
|REST2|`/2/:segment/badge_count.json`|34|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/friends/following/ids.json`|5|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/friends/following/list.json`|5|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/help/settings.json`|1|3|HTTP 304, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/traffic/map.json`|2|0|HTTP 200, API errors 0, transport 0|
|RESTContractClientWeb|`/1.1/translations/show.json`|0|2|HTTP 404, API errors 0, transport 0|
|SavedSearchesClientWeb|`/1.1/saved_searches/list.json`|1|0|HTTP 200, API errors 0, transport 0|
|SavedSearchesWeb|`/1.1/saved_searches/list.json`|0|1|HTTP 404, API errors 1, transport 0|
|SearchTimeline|`/:segment/:segment/:segment`|15|0|HTTP 200, API errors 0, transport 0|
|TweetDetail|`/:segment/:segment/:segment`|16|0|HTTP 200, API errors 0, transport 0|
|UserByRestId|`/:segment/:segment/:segment`|29|0|HTTP 200, API errors 0, transport 0|
|UserMedia|`/:segment/:segment/:segment`|1|0|HTTP 200, API errors 0, transport 0|
|UserRepliesTimeline|`/:segment/:segment/:segment`|1|0|HTTP 200, API errors 0, transport 0|
|UserTweets|`/:segment/:segment/:segment`|14|0|HTTP 200, API errors 0, transport 0|
|UsersREST|`/1.1/mutes/users/ids.json`|8|0|HTTP 200, API errors 0, transport 0|
|UsersREST|`/1.1/users/recommendations.json`|14|0|HTTP 200, API errors 0, transport 0|

前版の404/403はこの表に混ぜません。動画再生回数など、追加診断を停止している未修復機能はこの表に現れないことがあります。[残る問題](REMAINING.md)も参照してください。
