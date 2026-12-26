#define TE_TEST_BUILD 1
#define TE_STANDALONE_TEST_PREFERENCES 1
#import "TETransportNative.m"
#import "standalone/LegacyProtocol.h"
#import "standalone/FeatureOverrides.h"
#import "UpstreamOperationContracts.h"
#include <stdio.h>
#include <stdlib.h>
static NSUInteger protocolChecks;
static void checkProtocol(BOOL condition){protocolChecks++;if(!condition){fprintf(stderr,"FAIL protocol check %lu\n",(unsigned long)protocolChecks);exit(1);}}
@interface TEProtocolFixtureClient:NSObject<NSURLProtocolClient>
@property(nonatomic,strong) NSMutableArray *events;
@property(nonatomic,strong) NSHTTPURLResponse *response;
@property(nonatomic,strong) NSData *data;
@end
@implementation TEProtocolFixtureClient
- (instancetype)init {if((self=[super init]))_events=[NSMutableArray new];return self;}
- (void)URLProtocol:(NSURLProtocol *)protocol didReceiveResponse:(NSURLResponse *)response cacheStoragePolicy:(NSURLCacheStoragePolicy)policy {self.response=(id)response;[self.events addObject:@"response"];}
- (void)URLProtocol:(NSURLProtocol *)protocol didLoadData:(NSData *)data {self.data=data;[self.events addObject:@"data"];}
- (void)URLProtocolDidFinishLoading:(NSURLProtocol *)protocol {[self.events addObject:@"finish"];}
- (void)URLProtocol:(NSURLProtocol *)protocol didFailWithError:(NSError *)error {[self.events addObject:@"error"];}
- (void)URLProtocol:(NSURLProtocol *)protocol wasRedirectedToRequest:(NSURLRequest *)request redirectResponse:(NSURLResponse *)response {}
- (void)URLProtocol:(NSURLProtocol *)protocol cachedResponseIsValid:(NSCachedURLResponse *)cachedResponse {}
- (void)URLProtocol:(NSURLProtocol *)protocol didReceiveAuthenticationChallenge:(NSURLAuthenticationChallenge *)challenge {}
- (void)URLProtocol:(NSURLProtocol *)protocol didCancelAuthenticationChallenge:(NSURLAuthenticationChallenge *)challenge {}
@end
@interface TEProtocolFixture:TETweetProtocol
@property(nonatomic,strong) NSDictionary *fixture,*fixtureHeaders,*savedSession;
@property(nonatomic,strong) NSURLRequest *captured;
@property(nonatomic,strong) NSMutableArray *savedAccounts;
@property(nonatomic,assign) NSInteger fixtureStatus;
@property(nonatomic,assign) NSUInteger sends;
@property(nonatomic,assign) BOOL twice,cancelBeforeCallback,saveFails,deferCompletion,missingSession;
@property(nonatomic,copy) void (^pending)(NSData *,NSURLResponse *,NSError *);
- (void)deliverFixture;
@end
@implementation TEProtocolFixture
- (NSDictionary *)te_loadSession {if(self.missingSession)return nil;if(self.savedSession&&!self.saveFails)return self.savedSession;return @{@"auth_token":@"0123456789abcdef0123456789abcdef",@"ct0":@"0123456789abcdef0123456789abcdef"};}
- (OSStatus)te_saveSession:(NSDictionary *)session account:(NSString *)account {if(!self.savedAccounts)self.savedAccounts=[NSMutableArray new];[self.savedAccounts addObject:account];self.savedSession=session;return self.saveFails?errSecInteractionNotAllowed:errSecSuccess;}
- (void)te_send:(NSURLRequest *)request completion:(void (^)(NSData *,NSURLResponse *,NSError *))completion {
 self.captured=request;self.sends++;self.pending=completion;if(self.cancelBeforeCallback)[self stopLoading];if(!self.deferCompletion)[self deliverFixture];
}
- (void)deliverFixture {
 void (^completion)(NSData *,NSURLResponse *,NSError *)=self.pending;if(!completion)return;self.pending=nil;NSURLRequest *request=self.captured;
 NSData *data=[NSJSONSerialization dataWithJSONObject:self.fixture?:@{} options:0 error:NULL];
 NSHTTPURLResponse *response=[[NSHTTPURLResponse alloc]initWithURL:request.URL statusCode:self.fixtureStatus?:200 HTTPVersion:@"HTTP/1.1" headerFields:self.fixtureHeaders?:@{@"Content-Type":@"application/json",@"Content-Encoding":@"gzip"}];
 completion(data,response,nil);if(self.twice)completion(data,response,nil);
}
@end
static TEProtocolFixture *fixtureProtocol(NSString *path,TEProtocolFixtureClient *client){
 NSMutableURLRequest *request=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:[@"https://api.twitter.com"stringByAppendingString:path]]];
 [request setValue:@"OAuth oauth_token=\"22-TEWEBSESSION\"" forHTTPHeaderField:@"Authorization"];
 return [[TEProtocolFixture alloc]initWithRequest:request cachedResponse:nil client:client];
}
int main(){@autoreleasepool{
 NSDictionary *user=@{@"rest_id":@"22",@"core":@{@"screen_name":@"fixture",@"name":@"Fixture"},@"legacy":@{@"screen_name":@"fixture",@"name":@"Fixture"}};
 NSDictionary *viewer=@{@"data":@{@"viewer":@{@"user_results":@{@"result":user}}}};
 TEProtocolFixtureClient *client=[TEProtocolFixtureClient new];TEProtocolFixture *protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);protocol.fixture=viewer;
 checkProtocol([TETweetProtocol canInitWithRequest:protocol.request]);[protocol startLoading];
 checkProtocol(protocol.sends==1&&client.events.count==3);checkProtocol(protocol.transport.configuration.URLCredentialStorage==nil);checkProtocol(client.response.statusCode==200&&[client.response.URL isEqual:protocol.request.URL]);
 NSDictionary *decoded=[NSJSONSerialization JSONObjectWithData:client.data options:0 error:NULL];checkProtocol([decoded[@"id_str"]isEqual:@"22"]);
 [protocol te_deliverJSON:@{} status:200];checkProtocol(client.events.count==3);[protocol stopLoading];checkProtocol(client.events.count==3);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);protocol.fixture=viewer;protocol.twice=YES;[protocol startLoading];checkProtocol(client.events.count==3&&protocol.sends==1);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);[protocol stopLoading];[protocol startLoading];checkProtocol(client.events.count==0&&protocol.sends==0&&protocol.transport==nil);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);protocol.fixture=viewer;protocol.cancelBeforeCallback=YES;[protocol startLoading];checkProtocol(client.events.count==0&&protocol.stopped);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);protocol.fixture=@{@"unexpected":@YES};[protocol startLoading];checkProtocol(client.response.statusCode==502&&client.events.count==3);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);protocol.fixtureStatus=404;protocol.fixture=@{@"errors":@[@{@"code":@34}]};[protocol startLoading];checkProtocol(client.response.statusCode==404);checkProtocol(client.response.allHeaderFields[@"Content-Encoding"]==nil);
 for(NSUInteger fail=0;fail<2;fail++){
  client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/auth/1/xauth_password.json",client);protocol.fixture=viewer;protocol.loginSession=[protocol te_loadSession];protocol.saveFails=fail;[protocol te_verifyLogin];
  checkProtocol(client.response.statusCode==(fail?500:200));checkProtocol(protocol.savedAccounts.count==(fail?1:2));
  if(!fail){decoded=[NSJSONSerialization JSONObjectWithData:client.data options:0 error:NULL];checkProtocol([decoded[@"oauth_token"]isEqual:@"22-TEWEBSESSION"]);}
 }
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/auth/1/xauth_password.json",client);protocol.fixture=@{@"data":@{}};protocol.loginSession=[protocol te_loadSession];[protocol te_verifyLogin];checkProtocol(client.response.statusCode==502&&protocol.savedAccounts.count==0);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/auth/1/xauth_password.json",client);protocol.fixture=viewer;protocol.loginSession=[protocol te_loadSession];protocol.cancelBeforeCallback=YES;[protocol te_verifyLogin];checkProtocol(client.events.count==0&&protocol.savedAccounts.count==0);

 NSMutableArray *queued=[NSMutableArray new],*clients=[NSMutableArray new];
 for(NSUInteger i=0;i<30;i++){
  TEProtocolFixtureClient *sink=[TEProtocolFixtureClient new];NSString *uid=[NSString stringWithFormat:@"%lu",(unsigned long)(1000+i)];
  TEProtocolFixture *item=fixtureProtocol([@"/1.1/users/show.json?user_id="stringByAppendingString:uid],sink);item.deferCompletion=YES;
  NSMutableDictionary *value=[user mutableCopy];value[@"rest_id"]=uid;item.fixture=@{@"data":@{@"user":@{@"result":value}}};
  [queued addObject:item];[clients addObject:sink];[item startLoading];checkProtocol(sink.events.count==0&&item.sends==1);
 }
 for(NSUInteger n=30;n>0;n--){NSUInteger i=n-1;TEProtocolFixture *item=queued[i];TEProtocolFixtureClient *sink=clients[i];[item deliverFixture];NSDictionary *value=[NSJSONSerialization JSONObjectWithData:sink.data options:0 error:NULL];NSString *expected=[NSString stringWithFormat:@"%lu",(unsigned long)(1000+i)];checkProtocol([value[@"id_str"]isEqual:expected]&&sink.events.count==3);}

 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/statuses/user_timeline.json?screen_name=fixture",client);protocol.deferCompletion=YES;protocol.twice=YES;
 NSMutableDictionary *resolvedUser=[user mutableCopy];resolvedUser[@"rest_id"]=@"33";protocol.fixture=@{@"data":@{@"user":@{@"result":resolvedUser}}};
 [protocol startLoading];[protocol startLoading];checkProtocol(protocol.sends==1&&[protocol.captured.URL.path.lastPathComponent isEqual:@"UserByScreenName"]);
 [protocol deliverFixture];checkProtocol(protocol.sends==2&&[protocol.plan.identifier isEqual:@"33"]);
 NSDictionary *resolvedVariables=RequestVariables(protocol.captured);checkProtocol([resolvedVariables[@"userId"]isEqual:@"33"]);
 protocol.fixture=@{@"data":@{@"user":@{@"result":@{@"timeline_v2":@{@"timeline":@{@"instructions":@[@{@"entries":@[]}]}}}}}};
 [protocol deliverFixture];checkProtocol(client.response.statusCode==200&&client.events.count==3&&[client.response.URL isEqual:protocol.request.URL]);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/statuses/user_timeline.json?screen_name=fixture",client);protocol.deferCompletion=YES;protocol.fixture=@{@"data":@{}};[protocol startLoading];[protocol stopLoading];[protocol deliverFixture];checkProtocol(protocol.sends==1&&client.events.count==0);
 checkProtocol(TEStandaloneFeatureBool(@"ntab_urt",NO));checkProtocol(TEStandaloneFeatureBool(@"ios_ntab_urt_6720",NO));
 checkProtocol([TEStandaloneFeatureString(@"ntab_urt",@"old")isEqual:@"ntab_urt"]);
 checkProtocol(!TEStandaloneFeatureBool(@"unknown",NO));checkProtocol(TEStandaloneFeatureBool(@"unknown",YES));
 checkProtocol([TEStandaloneFeatureString(@"unknown",@"old")isEqual:@"old"]);
 checkProtocol([TEStandaloneFeatureString(@"urt_profile_tweets_timeline_fixture",nil)isEqual:@"enabled"]);
 checkProtocol(!TEStandaloneFeatureBool(@"urt_profile_tweets_timeline_fixture",NO));
 checkProtocol(!TEStandaloneNotificationFeature(@42));checkProtocol(!TEStandaloneProfileFeature(NSNull.null));

 // Every reconstructed operation must accept its own upstream response path.
 NSDictionary *fixtureTweet=@{@"__typename":@"Tweet",@"rest_id":@"44",@"core":@{@"user_results":@{@"result":user}},@"legacy":@{@"full_text":@"fixture",@"entities":@{@"urls":@[],@"hashtags":@[],@"user_mentions":@[]}}};
 NSDictionary *fixtureEntry=@{@"entryId":@"tweet-44",@"sortIndex":@"999",@"content":@{@"itemContent":@{@"tweet_results":@{@"result":fixtureTweet}}}};
 NSDictionary *timelinePaths=@{@"HomeTimeline":@"home.home_timeline_urt.instructions",@"HomeLatestTimeline":@"home.home_timeline_urt.instructions",@"TweetDetail":@"threaded_conversation_with_injections_v2.instructions",@"UserTweets":@"user.result.timeline_v2.timeline.instructions",@"UserTweetsAndReplies":@"user.result.timeline_v2.timeline.instructions",@"UserRepliesTimeline":@"user.result.timeline_v2.timeline.instructions",@"UserMedia":@"user.result.timeline_v2.timeline.instructions",@"Likes":@"user.result.timeline_v2.timeline.instructions",@"SearchTimeline":@"search_by_raw_query.search_timeline.timeline.instructions",@"Bookmarks":@"bookmark_timeline_v2.timeline.instructions",@"NotificationsTimeline":@"viewer_v2.user_results.result.notification_timeline.timeline.instructions"};
 NSDictionary *tweetPaths=@{@"TweetResultByRestId":@"tweetResult.result",@"CreateTweet":@"create_tweet.tweet_results.result",@"CreateNoteTweet":@"notetweet_create.tweet_results.result",@"CreateRetweet":@"create_retweet.retweet_results.result",@"DeleteRetweet":@"unretweet.source_tweet_results.result"};
 NSDictionary *ackFields=@{@"FavoriteTweet":@"favorite_tweet",@"UnfavoriteTweet":@"unfavorite_tweet",@"CreateBookmark":@"tweet_bookmark_put",@"DeleteBookmark":@"tweet_bookmark_delete",@"DeleteTweet":@"delete_tweet",@"PinTweet":@"pin_tweet",@"UnpinTweet":@"unpin_tweet"};
 for(NSArray *row in TEUpstreamContractFixtures()){
  NSString *op=row[0],*path=timelinePaths[op]?:tweetPaths[op];id data=nil;
  if(path){id value=timelinePaths[op]?@[@{@"entries":@[fixtureEntry]}]:fixtureTweet;for(NSString *key in [[path componentsSeparatedByString:@"."]reverseObjectEnumerator])value=@{key:value};data=value;}
  else if([@[@"UserByRestId",@"UserByScreenName"]containsObject:op])data=@{@"user":@{@"result":user}};
  else if([op isEqual:@"Viewer"])data=viewer[@"data"];
  else if([@[@"UsersByRestIds",@"UsersByScreenNames"]containsObject:op])data=@{@"users":@[@{@"result":user}]};
  else if(ackFields[op])data=@{ackFields[op]:[@[@"DeleteTweet",@"PinTweet",@"UnpinTweet"]containsObject:op]?@{}:@"Done"};
  checkProtocol(data!=nil);TEStandalonePlan *plan=[TEStandalonePlan new];plan.operation=op;plan.identifier=@"44";plan.timeline=@"Fixture";
  id converted=TEStandaloneLegacyResponse(@{@"data":data},plan,TEListLegacyUser,TEListLegacyTweet);checkProtocol(converted!=nil&&[NSJSONSerialization isValidJSONObject:converted]);
  if(timelinePaths[op]){checkProtocol([converted[@"globalObjects"][@"tweets"][@"44"][@"full_text"]isEqual:@"fixture"]);checkProtocol([converted[@"globalObjects"][@"users"][@"22"][@"screen_name"]isEqual:@"fixture"]);}
  else if(tweetPaths[op])checkProtocol([converted[@"id_str"]isEqual:@"44"]&&[converted[@"user"][@"id_str"]isEqual:@"22"]);
  else if([converted isKindOfClass:NSArray.class])checkProtocol([converted count]==1&&[converted[0][@"id_str"]isEqual:@"22"]);
  else if([@[@"UserByRestId",@"UserByScreenName",@"Viewer"]containsObject:op])checkProtocol([converted[@"id_str"]isEqual:@"22"]);
  checkProtocol(TEStandaloneLegacyResponse(@{@"data":@{}},plan,TEListLegacyUser,TEListLegacyTweet)==nil);
  NSDictionary *rejected=@{@"errors":@[@{@"code":@32}]};checkProtocol(TEStandaloneLegacyResponse(rejected,plan,TEListLegacyUser,TEListLegacyTweet)==rejected);
 }

 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/settings.json",client);protocol.fixture=@{@"fixture":@YES};protocol.fixtureHeaders=@{@"Set-Cookie":@"ct0=fixture-rotated-csrf-value; Path=/; Secure"};[protocol startLoading];checkProtocol(protocol.savedAccounts.count==1&&[protocol.savedAccounts[0]isEqual:@"22"]);checkProtocol([protocol.savedSession[@"ct0"]isEqual:@"fixture-rotated-csrf-value"]);checkProtocol([protocol.savedSession[@"auth_token"]isEqual:[protocol te_loadSession][@"auth_token"]]);checkProtocol(client.response.statusCode==200&&client.response.allHeaderFields[@"Set-Cookie"]==nil);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/settings.json",client);protocol.fixtureHeaders=@{@"Set-Cookie":@"ct0=fixture-rotated-csrf-value; Path=/"};protocol.cancelBeforeCallback=YES;[protocol startLoading];checkProtocol(protocol.savedAccounts.count==0);
 {
  // Share extension: multipart text + image -> INIT, APPEND, FINALIZE, CreateTweet.
  NSMutableURLRequest *share=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:@"https://api.twitter.com/1.1/statuses/update_with_media.json"]];share.HTTPMethod=@"POST";
  [share setValue:@"OAuth oauth_token=\"22-TEWEBSESSION\"" forHTTPHeaderField:@"Authorization"];[share setValue:@"multipart/form-data; boundary=XX" forHTTPHeaderField:@"Content-Type"];
  NSData *(^form)(BOOL)=^NSData *(BOOL image){NSMutableData *d=[[@"--XX\r\nContent-Disposition: form-data; name=\"status\"\r\n\r\nA & B\r\n" dataUsingEncoding:NSUTF8StringEncoding]mutableCopy];if(image){[d appendData:[@"--XX\r\nContent-Disposition: form-data; name=\"media\"; filename=\"image.jpg\"\r\n\r\n" dataUsingEncoding:NSUTF8StringEncoding]];[d appendData:[NSMutableData dataWithLength:600*1024]];[d appendData:[@"\r\n" dataUsingEncoding:NSUTF8StringEncoding]];}[d appendData:[@"--XX--\r\n" dataUsingEncoding:NSUTF8StringEncoding]];return d;};
  share.HTTPBody=form(YES);checkProtocol([TETweetProtocol canInitWithRequest:share]);checkProtocol([TEMediaPostParts(share.HTTPBody,@"multipart/form-data; boundary=XX")[@"media"]length]==600*1024);
  client=[TEProtocolFixtureClient new];protocol=[[TEProtocolFixture alloc]initWithRequest:share cachedResponse:nil client:client];protocol.fixture=@{@"media_id_string":@"99",@"data":@{@"create_tweet":@{@"tweet_results":@{@"result":@{}}}}};[protocol startLoading];
  checkProtocol(protocol.sends==5);checkProtocol([protocol.captured.URL.path hasSuffix:@"/CreateTweet"]);
  NSDictionary *vars=[NSJSONSerialization JSONObjectWithData:protocol.captured.HTTPBody options:0 error:NULL][@"variables"];checkProtocol([vars[@"tweet_text"]isEqual:@"A & B"]&&[[vars[@"media"][@"media_entities"]firstObject][@"media_id"]isEqual:@"99"]);
  share.HTTPBody=form(NO);client=[TEProtocolFixtureClient new];protocol=[[TEProtocolFixture alloc]initWithRequest:share cachedResponse:nil client:client];[protocol startLoading];checkProtocol(protocol.sends==0&&client.response.statusCode==400);
  share.HTTPBody=form(YES);client=[TEProtocolFixtureClient new];protocol=[[TEProtocolFixture alloc]initWithRequest:share cachedResponse:nil client:client];protocol.fixtureStatus=403;[protocol startLoading];checkProtocol(protocol.sends==1&&client.response.statusCode==403);
  checkProtocol([TEWebSessionSharedGroup(@"ABC.com.atebits.Tweetie2")isEqual:@"ABC.com.atebits.Tweetie2.oauth"]&&!TEWebSessionSharedGroup(@"ABC.com.atebits.Tweetie2.oauth"));
 }
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/statuses/update.json",client);[protocol startLoading];checkProtocol(client.response.statusCode==400&&protocol.sends==0);
 client=[TEProtocolFixtureClient new];protocol=fixtureProtocol(@"/1.1/account/verify_credentials.json",client);protocol.missingSession=YES;[protocol startLoading];checkProtocol(client.response.statusCode==401&&protocol.sends==0);
 printf("PASS %lu standalone protocol lifecycle checks; fixture transport and fixture session store only\n",(unsigned long)protocolChecks);
}}
