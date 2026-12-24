#pragma once
// TweetEnabler 0.3.7 defaults; himais0giiiin, MIT.
#import <Foundation/Foundation.h>

// Latest GraphQL queryIds extracted from x.com web client bundles (2026-11).
static NSString *const kQueryIdCreateTweet          = @"l4hk8uVGvR-a8kzQ4nOhPA";
static NSString *const kQueryIdCreateNoteTweet      = @"seOZkIS8AysCGfPo6yYPVA";
static NSString *const kQueryIdDeleteTweet          = @"nxpZCY2K-I6QoFHAHeojFQ";
static NSString *const kQueryIdFavorite             = @"lI07N6Otwv1PhnEgXILM7A";
static NSString *const kQueryIdUnfavorite           = @"ZYKSe-w7KEslx3JhSIk5LA";
static NSString *const kQueryIdRetweet              = @"mbRO74GrOvSfRcJnlMapnQ";
static NSString *const kQueryIdUnretweet            = @"ZyZigVsNiFO6v1dEks1eWg";
static NSString *const kQueryIdCreateBookmark       = @"aoDbu3RHznuiSkQ9aNM67Q";
static NSString *const kQueryIdDeleteBookmark       = @"Wlmlj2-xzyS1GN3a6cj-mQ";
static NSString *const kQueryIdPinTweet             = @"VIHsNu89pK-kW35JpHq7Xw";
static NSString *const kQueryIdUnpinTweet           = @"BhKei844ypCyLYCg0nwigw";
static NSString *const kQueryIdFavoriters           = @"diuvnEjS_ktAbqk2OK9HtA"; // Favoriters
static NSString *const kQueryIdRetweeters           = @"7jk5HUlv3Xm8zqRCWo8S_Q"; // Retweeters
static NSString *const kQueryIdConnectTabTimeline = @"6dgsepFxJpz1kU0fNKWeXg"; // ConnectTabTimeline

static NSString *const kQueryIdShow                 = @"U8lc5aomF5krJzZ9vJ9wxg"; // TweetResultByRestId
static NSString *const kQueryIdTweetDetail          = @"dQDdKtt882nl-Km98FJGSQ"; // TweetDetail
static NSString *const kQueryIdUserByScreen         = @"AMIBMjtxEEATh4z8V9GtRg"; // UserByScreenName
static NSString *const kQueryIdUserByRestId         = @"mxaYWwt52eAb6OAzYHMVzg"; // UserByRestId
static NSString *const kQueryIdUsersByRestIds       = @"ubfbnAM4qTlMTOYleYhXSg"; // UsersByRestIds
static NSString *const kQueryIdUsersByScreenNames   = @"cACg_kWQkzNQ74lcK5rksQ"; // UsersByScreenNames
static NSString *const kQueryIdViewer               = @"TpQxQtWMTMnIAMPlMGMqNw"; // Viewer

static NSString *const kQueryIdUserTweets           = @"D6z-FJI2pKuwEeYYxVIGbg"; // UserTweets
static NSString *const kQueryIdUserTweetsAndReplies = @"FmuxExUC21Xn_C2NwtX5sQ"; // UserTweetsAndReplies (OAuth1)
static NSString *const kQueryIdUserRepliesTimeline  = @"fpl-c0_APDI3nZ1CeeBMbg"; // UserRepliesTimeline (Web)
static NSString *const kQueryIdUserMedia            = @"iTSlWbsmD00dAE7Sk9xvIw"; // UserMedia
static NSString *const kQueryIdLikes                = @"ZjyvI1V9gajq5eclHCObzA"; // Likes
static NSString *const kQueryIdBookmarks            = @"fjf5b5Lu82lYMSBRhppK2g"; // Bookmarks
static NSString *const kQueryIdSearchTimeline       = @"vLHjqbDv7TPFMBkIIO1nOA"; // SearchTimeline
static NSString *const kQueryIdHomeTimeline         = @"KmJCeZ__ef1fNos7tKN_fg"; // HomeTimeline
static NSString *const kQueryIdHomeLatestTimeline   = @"IVA5BUbeYPTrpYekQH7jiA"; // HomeLatestTimeline
static NSString *const kQueryIdNotificationsTimeline = @"XANkUc-HLIcCl8q85rGC2A"; // NotificationsTimeline

// Superset of all required GraphQL feature switches verified HTTP 200 across all 19 operations.
static NSString *const kTEFullFeaturesJSON =
    @"{\"rweb_video_screen_enabled\":false,"
    @"\"rweb_cashtags_enabled\":true,"
    @"\"profile_label_improvements_pcf_label_in_post_enabled\":true,"
    @"\"responsive_web_profile_redirect_enabled\":true,"
    @"\"rweb_tipjar_consumption_enabled\":false,"
    @"\"verified_phone_label_enabled\":false,"
    @"\"creator_subscriptions_tweet_preview_api_enabled\":true,"
    @"\"responsive_web_graphql_timeline_navigation_enabled\":true,"
    @"\"premium_content_api_read_enabled\":false,"
    @"\"communities_web_enable_tweet_community_results_fetch\":true,"
    @"\"c9s_tweet_anatomy_moderator_badge_enabled\":true,"
    @"\"responsive_web_grok_analyze_button_fetch_trends_enabled\":false,"
    @"\"responsive_web_grok_analyze_post_followups_enabled\":true,"
    @"\"rweb_cashtags_composer_attachment_enabled\":true,"
    @"\"responsive_web_jetfuel_frame\":true,"
    @"\"rweb_sports_post_context_enabled\":true,"
    @"\"x_elections_post_context_enabled\":true,"
    @"\"responsive_web_grok_share_attachment_enabled\":true,"
    @"\"responsive_web_grok_annotations_enabled\":true,"
    @"\"articles_preview_enabled\":true,"
    @"\"responsive_web_edit_tweet_api_enabled\":true,"
    @"\"rweb_conversational_replies_downvote_enabled\":false,"
    @"\"graphql_is_translatable_rweb_tweet_is_translatable_enabled\":true,"
    @"\"view_counts_everywhere_api_enabled\":true,"
    @"\"longform_notetweets_consumption_enabled\":true,"
    @"\"responsive_web_twitter_article_tweet_consumption_enabled\":true,"
    @"\"content_disclosure_indicator_enabled\":true,"
    @"\"content_disclosure_ai_generated_indicator_enabled\":true,"
    @"\"responsive_web_grok_show_grok_translated_post\":true,"
    @"\"responsive_web_grok_analysis_button_from_backend\":true,"
    @"\"post_ctas_fetch_enabled\":false,"
    @"\"freedom_of_speech_not_reach_fetch_enabled\":true,"
    @"\"standardized_nudges_misinfo\":true,"
    @"\"tweet_with_visibility_results_prefer_gql_limited_actions_policy_enabled\":true,"
    @"\"longform_notetweets_rich_text_read_enabled\":true,"
    @"\"longform_notetweets_inline_media_enabled\":false,"
    @"\"responsive_web_grok_image_annotation_enabled\":true,"
    @"\"responsive_web_grok_imagine_annotation_enabled\":true,"
    @"\"responsive_web_grok_community_note_auto_translation_is_enabled\":true,"
    @"\"responsive_web_enhance_cards_enabled\":false,"
    @"\"responsive_web_nested_quote_preview_enabled\":true,"
    @"\"responsive_web_made_on_x_label_enabled\":true,"
    @"\"responsive_web_graphql_skip_user_profile_image_extensions_enabled\":false,"
    @"\"hidden_profile_subscriptions_enabled\":true,"
    @"\"subscriptions_verification_info_is_identity_verified_enabled\":true,"
    @"\"subscriptions_verification_info_verified_since_enabled\":true,"
    @"\"highlights_tweets_tab_ui_enabled\":true,"
    @"\"responsive_web_twitter_article_notes_tab_enabled\":true,"
    @"\"subscriptions_feature_can_gift_premium\":false,"
    @"\"subscriptions_upsells_api_enabled\":false}";

static NSString *const kTEFullFieldTogglesJSON =
    @"{\"withArticleRichContentState\":true,"
    @"\"withArticlePlainText\":false,"
    @"\"withArticleSummaryText\":false,"
    @"\"withArticleVoiceOver\":false,"
    @"\"withGrokAnalyze\":false,"
    @"\"withDisallowedReplyControls\":false,"
    @"\"withPayments\":false,"
    @"\"withDmBlocks\":false,"
    @"\"withAuxiliaryUserLabels\":true}";
