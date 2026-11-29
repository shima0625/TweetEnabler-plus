#pragma once
// Operation constants reconstructed from TweetEnabler 0.3.7; himais0giiiin (MIT).
#import <Foundation/Foundation.h>
static NSDictionary *TEUpstreamOperations(void){return @{
 @"Viewer":@[@"viewer_query_id",@"TpQxQtWMTMnIAMPlMGMqNw"],
 @"HomeTimeline":@[@"home_query_id",@"KmJCeZ__ef1fNos7tKN_fg"],
 @"HomeLatestTimeline":@[@"home_latest_query_id",@"IVA5BUbeYPTrpYekQH7jiA"],
 @"TweetResultByRestId":@[@"show_query_id",@"U8lc5aomF5krJzZ9vJ9wxg"],
 @"TweetDetail":@[@"tweet_detail_query_id",@"dQDdKtt882nl-Km98FJGSQ"],
 @"UserByRestId":@[@"user_rest_query_id",@"mxaYWwt52eAb6OAzYHMVzg"],
 @"UserByScreenName":@[@"user_screen_query_id",@"AMIBMjtxEEATh4z8V9GtRg"],
 @"UsersByRestIds":@[@"users_rest_query_id",@"ubfbnAM4qTlMTOYleYhXSg"],
 @"UsersByScreenNames":@[@"users_screen_query_id",@"cACg_kWQkzNQ74lcK5rksQ"],
 @"UserTweets":@[@"user_tweets_query_id",@"FmuxExUC21Xn_C2NwtX5sQ"],
 @"UserTweetsAndReplies":@[@"user_replies_query_id",@"fpl-c0_APDI3nZ1CeeBMbg"],
 @"UserRepliesTimeline":@[@"user_replies_web_query_id",@"D6z-FJI2pKuwEeYYxVIGbg"],
 @"UserMedia":@[@"user_media_query_id",@"iTSlWbsmD00dAE7Sk9xvIw"],
 @"Likes":@[@"likes_query_id",@"ZjyvI1V9gajq5eclHCObzA"],
 @"SearchTimeline":@[@"search_query_id",@"vLHjqbDv7TPFMBkIIO1nOA"],
 @"Bookmarks":@[@"bookmarks_query_id",@"fjf5b5Lu82lYMSBRhppK2g"],
 @"NotificationsTimeline":@[@"notifications_query_id",@"XANkUc-HLIcCl8q85rGC2A"],
 @"CreateTweet":@[@"query_id",@"l4hk8uVGvR-a8kzQ4nOhPA"],
 @"CreateNoteTweet":@[@"note_tweet_query_id",@"seOZkIS8AysCGfPo6yYPVA"],
 @"DeleteTweet":@[@"delete_query_id",@"nxpZCY2K-I6QoFHAHeojFQ"],
 @"FavoriteTweet":@[@"favorite_query_id",@"lI07N6Otwv1PhnEgXILM7A"],
 @"UnfavoriteTweet":@[@"unfavorite_query_id",@"ZYKSe-w7KEslx3JhSIk5LA"],
 @"CreateRetweet":@[@"retweet_query_id",@"mbRO74GrOvSfRcJnlMapnQ"],
 @"DeleteRetweet":@[@"unretweet_query_id",@"ZyZigVsNiFO6v1dEks1eWg"],
 @"CreateBookmark":@[@"bookmark_add_query_id",@"aoDbu3RHznuiSkQ9aNM67Q"],
 @"DeleteBookmark":@[@"bookmark_remove_query_id",@"Wlmlj2-xzyS1GN3a6cj-mQ"],
 @"PinTweet":@[@"pin_query_id",@"VIHsNu89pK-kW35JpHq7Xw"],
 @"UnpinTweet":@[@"unpin_query_id",@"BhKei844ypCyLYCg0nwigw"],
};}
static NSDictionary *TEUpstreamFeatures(NSDictionary *preferences){
 id override=preferences[@"features"];if([override isKindOfClass:NSString.class]){id value=[NSJSONSerialization JSONObjectWithData:[override dataUsingEncoding:NSUTF8StringEncoding] options:0 error:NULL];if([value isKindOfClass:NSDictionary.class])return value;}
 static NSDictionary *features;static dispatch_once_t once;dispatch_once(&once,^{features=[NSJSONSerialization JSONObjectWithData:[@"{\"rweb_video_screen_enabled\":false,\"rweb_cashtags_enabled\":true,\"profile_label_improvements_pcf_label_in_post_enabled\":true,\"responsive_web_profile_redirect_enabled\":true,\"rweb_tipjar_consumption_enabled\":false,\"verified_phone_label_enabled\":false,\"creator_subscriptions_tweet_preview_api_enabled\":true,\"responsive_web_graphql_timeline_navigation_enabled\":true,\"premium_content_api_read_enabled\":false,\"communities_web_enable_tweet_community_results_fetch\":true,\"c9s_tweet_anatomy_moderator_badge_enabled\":true,\"responsive_web_grok_analyze_button_fetch_trends_enabled\":false,\"responsive_web_grok_analyze_post_followups_enabled\":true,\"rweb_cashtags_composer_attachment_enabled\":true,\"responsive_web_jetfuel_frame\":true,\"rweb_sports_post_context_enabled\":true,\"x_elections_post_context_enabled\":true,\"responsive_web_grok_share_attachment_enabled\":true,\"responsive_web_grok_annotations_enabled\":true,\"articles_preview_enabled\":true,\"responsive_web_edit_tweet_api_enabled\":true,\"rweb_conversational_replies_downvote_enabled\":false,\"graphql_is_translatable_rweb_tweet_is_translatable_enabled\":true,\"view_counts_everywhere_api_enabled\":true,\"longform_notetweets_consumption_enabled\":true,\"responsive_web_twitter_article_tweet_consumption_enabled\":true,\"content_disclosure_indicator_enabled\":true,\"content_disclosure_ai_generated_indicator_enabled\":true,\"responsive_web_grok_show_grok_translated_post\":true,\"responsive_web_grok_analysis_button_from_backend\":true,\"post_ctas_fetch_enabled\":false,\"freedom_of_speech_not_reach_fetch_enabled\":true,\"standardized_nudges_misinfo\":true,\"tweet_with_visibility_results_prefer_gql_limited_actions_policy_enabled\":true,\"longform_notetweets_rich_text_read_enabled\":true,\"longform_notetweets_inline_media_enabled\":false,\"responsive_web_grok_image_annotation_enabled\":true,\"responsive_web_grok_imagine_annotation_enabled\":true,\"responsive_web_grok_community_note_auto_translation_is_enabled\":true,\"responsive_web_enhance_cards_enabled\":false,\"responsive_web_nested_quote_preview_enabled\":true,\"responsive_web_made_on_x_label_enabled\":true,\"responsive_web_graphql_skip_user_profile_image_extensions_enabled\":false,\"hidden_profile_subscriptions_enabled\":true,\"subscriptions_verification_info_is_identity_verified_enabled\":true,\"subscriptions_verification_info_verified_since_enabled\":true,\"highlights_tweets_tab_ui_enabled\":true,\"responsive_web_twitter_article_notes_tab_enabled\":true,\"subscriptions_feature_can_gift_premium\":false,\"subscriptions_upsells_api_enabled\":false}" dataUsingEncoding:NSUTF8StringEncoding] options:0 error:NULL];});return features;
}
static NSDictionary *TEUpstreamFieldToggles(void){return [NSJSONSerialization JSONObjectWithData:[@"{\"withArticleRichContentState\":true,\"withArticlePlainText\":false,\"withArticleSummaryText\":false,\"withArticleVoiceOver\":false,\"withGrokAnalyze\":false,\"withDisallowedReplyControls\":false,\"withPayments\":false,\"withDmBlocks\":false,\"withAuxiliaryUserLabels\":true}" dataUsingEncoding:NSUTF8StringEncoding] options:0 error:NULL];}
