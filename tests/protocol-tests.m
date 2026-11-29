#define TE_TEST_BUILD 1
#define TE_STANDALONE_TEST_PREFERENCES 1
#import "TETransportNative.m"
#import "standalone/LegacyProtocol.h"
#import "standalone/FeatureOverrides.h"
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
@property(nonatomic,strong) NSDictionary *fixture;
@property(nonatomic,strong) NSURLRequest *captured;
@property(nonatomic,strong) NSMutableArray *savedAccounts;
@property(nonatomic,assign) NSInteger fixtureStatus;
@property(nonatomic,assign) NSUInteger sends;
@property(nonatomic,assign) BOOL twice,cancelBeforeCallback,saveFails,deferCompletion;
@property(nonatomic,copy) void (^pending)(NSData *,NSURLResponse *,NSError *);
- (void)deliverFixture;
@end
@implementation TEProtocolFixture
- (NSDictionary *)te_loadSession {return @{@"auth_token":@"0123456789abcdef0123456789abcdef",@"ct0":@"0123456789abcdef0123456789abcdef"};}
- (OSStatus)te_saveSession:(NSDictionary *)session account:(NSString *)account {if(!self.savedAccounts)self.savedAccounts=[NSMutableArray new];[self.savedAccounts addObject:account];return self.saveFails?errSecInteractionNotAllowed:errSecSuccess;}
- (void)te_send:(NSURLRequest *)request completion:(void (^)(NSData *,NSURLResponse *,NSError *))completion {
 self.captured=request;self.sends++;self.pending=completion;if(self.cancelBeforeCallback)[self stopLoading];if(!self.deferCompletion)[self deliverFixture];
}
- (void)deliverFixture {
 void (^completion)(NSData *,NSURLResponse *,NSError *)=self.pending;if(!completion)return;self.pending=nil;NSURLRequest *request=self.captured;
 NSData *data=[NSJSONSerialization dataWithJSONObject:self.fixture?:@{} options:0 error:NULL];
 NSHTTPURLResponse *response=[[NSHTTPURLResponse alloc]initWithURL:request.URL statusCode:self.fixtureStatus?:200 HTTPVersion:@"HTTP/1.1" headerFields:@{@"Content-Type":@"application/json",@"Content-Encoding":@"gzip"}];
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
 checkProtocol(protocol.sends==1&&client.events.count==3);checkProtocol(client.response.statusCode==200&&[client.response.URL isEqual:protocol.request.URL]);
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
 printf("PASS %lu standalone protocol lifecycle checks; fixture transport and fixture session store only\n",(unsigned long)protocolChecks);
}}
