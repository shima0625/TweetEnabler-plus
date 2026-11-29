#pragma once
// URT response layout reconstructed from upstream 0x199e8, 0x1acc8,
// 0x1d214 and 0x1f228. Original author: himais0giiiin (MIT).
#import <Foundation/Foundation.h>
#import "ValueChecks.h"
typedef NSDictionary *(*TEStandaloneNormalizer)(id);
static BOOL TEStandaloneRelatedEntryID(id value){return [value isKindOfClass:NSString.class]&&([value hasPrefix:@"tweetdetailrelatedtweets-"]||[value hasPrefix:@"tweetdetail-related-tweets-"]||[value hasPrefix:@"relatedtweets-"]);}
static NSDictionary *TEStandaloneDictionary(id value){return [value isKindOfClass:NSDictionary.class]?value:nil;}
@interface TEStandaloneTimeline : NSObject
@property(nonatomic,strong) NSMutableDictionary *tweets,*users;
@property(nonatomic,strong) NSMutableArray *entries,*arrayItems;
@property(nonatomic,strong) NSMutableSet *seenEntries,*seenItems;
@property(nonatomic,assign) TEStandaloneNormalizer tweetNormalizer,userNormalizer;
@property(nonatomic,assign) NSUInteger remaining,modules,relatedModules,independentRows;
- (NSDictionary *)flattenTweet:(NSDictionary *)tweet depth:(NSUInteger)depth;
- (NSDictionary *)item:(NSDictionary *)content;
- (void)entry:(NSDictionary *)entry conversation:(BOOL)conversation;
- (id)convert:(NSArray *)instructions timeline:(NSString *)timeline asArray:(BOOL)asArray conversation:(BOOL)conversation;
@end
@implementation TEStandaloneTimeline
- (instancetype)init {
 if((self=[super init])){_tweets=[NSMutableDictionary new];_users=[NSMutableDictionary new];_entries=[NSMutableArray new];_arrayItems=[NSMutableArray new];_seenEntries=[NSMutableSet new];_seenItems=[NSMutableSet new];_remaining=10000;}return self;
}
- (NSDictionary *)flattenTweet:(NSDictionary *)tweet depth:(NSUInteger)depth {
 if(depth>20||!self.remaining||!TEStandaloneDictionary(tweet)||!TEStandaloneIdentifier(tweet[@"id_str"]))return nil;
 self.remaining--;NSString *ident=tweet[@"id_str"];if(self.tweets[ident])return self.tweets[ident];
 NSMutableDictionary *flat=[tweet mutableCopy];self.tweets[ident]=flat;
 NSDictionary *user=TEStandaloneDictionary(tweet[@"user"]);NSString *uid=user[@"id_str"];
 if(TEStandaloneIdentifier(uid)){self.users[uid]=user;flat[@"user_id_str"]=uid;flat[@"user_id"]=@([uid longLongValue]);}
 [flat removeObjectForKey:@"user"];
 for(NSString *key in @[@"retweeted_status",@"quoted_status"]){
  NSDictionary *child=[self flattenTweet:TEStandaloneDictionary(tweet[key]) depth:depth+1];
  if(child){NSString *childID=child[@"id_str"];flat[[key stringByAppendingString:@"_id_str"]]=childID;flat[[key stringByAppendingString:@"_id"]]=@([childID longLongValue]);if([key isEqual:@"quoted_status"])flat[@"is_quote_status"]=@YES;}
  [flat removeObjectForKey:key];
 }
 for(NSString *key in @[@"contributors",@"coordinates",@"geo",@"place",@"supplemental_language",@"in_reply_to_screen_name",@"in_reply_to_status_id",@"in_reply_to_status_id_str",@"in_reply_to_user_id",@"in_reply_to_user_id_str"])if(!flat[key])flat[key]=NSNull.null;
 if(!flat[@"truncated"])flat[@"truncated"]=@NO;
 if(!flat[@"possibly_sensitive"])flat[@"possibly_sensitive"]=@NO;
 if(!flat[@"possibly_sensitive_editable"])flat[@"possibly_sensitive_editable"]=@YES;
 if(TEStandaloneIdentifier(flat[@"conversation_id_str"])&&!flat[@"conversation_id"])flat[@"conversation_id"]=@([flat[@"conversation_id_str"]longLongValue]);
 return flat;
}
- (NSDictionary *)item:(NSDictionary *)content {
 if(!TEStandaloneDictionary(content)||!self.remaining)return nil;self.remaining--;
 if(content[@"promotedMetadata"])return nil;
 NSString *type=content[@"itemType"]?:content[@"entryType"]?:content[@"__typename"];
 if([type isEqual:@"TimelineTimelineCursor"]){NSString *value=content[@"value"],*kind=content[@"cursorType"];if(![value isKindOfClass:NSString.class]||!value.length)return nil;if(![kind isKindOfClass:NSString.class])kind=@"ShowMore";NSMutableDictionary *cursor=[@{@"value":value,@"cursorType":kind}mutableCopy];if(content[@"displayTreatment"])cursor[@"displayTreatment"]=content[@"displayTreatment"];if([kind isEqual:@"Bottom"])cursor[@"stopOnEmptyResponse"]=@NO;return @{@"operation":@{@"cursor":cursor}};}
 NSDictionary *userResult=TEStandaloneDictionary(content[@"user_results"]);
 if(userResult||[type isEqual:@"TimelineUser"]){NSDictionary *user=self.userNormalizer?self.userNormalizer(userResult[@"result"]):nil;NSString *ident=user[@"id_str"];if(!TEStandaloneIdentifier(ident))return nil;NSString *key=[@"user-"stringByAppendingString:ident];if([self.seenItems containsObject:key])return nil;[self.seenItems addObject:key];self.users[ident]=user;[self.arrayItems addObject:user];return @{@"item":@{@"content":@{@"user":@{@"id":ident,@"displayType":@"User"}}}};}
 NSDictionary *result=TEStandaloneDictionary(content[@"tweet_results"]);NSDictionary *tweet=self.tweetNormalizer?self.tweetNormalizer(result[@"result"]):nil;
 NSDictionary *flat=[self flattenTweet:tweet depth:0];NSString *ident=flat[@"id_str"];if(!ident)return nil;
 NSString *key=[@"tweet-"stringByAppendingString:ident];if([self.seenItems containsObject:key])return nil;[self.seenItems addObject:key];[self.arrayItems addObject:tweet];NSMutableDictionary *reference=[@{@"id":ident,@"displayType":@"Tweet"}mutableCopy];
 if(content[@"socialContext"])reference[@"socialContext"]=content[@"socialContext"];
 return @{@"item":@{@"content":@{@"tweet":reference}}};
}
- (void)entry:(NSDictionary *)entry conversation:(BOOL)conversation {
 if(!TEStandaloneDictionary(entry)||!self.remaining)return;
 NSString *ident=entry[@"entryId"],*sort=entry[@"sortIndex"];
 if(![ident isKindOfClass:NSString.class]||[ident hasPrefix:@"promoted-"]||[ident hasPrefix:@"who-to-follow"]||[self.seenEntries containsObject:ident])return;
 if(conversation&&TEStandaloneRelatedEntryID(ident)){self.relatedModules++;return;}
 NSDictionary *content=TEStandaloneDictionary(entry[@"content"]);if(!content)return;
 NSArray *children=[content[@"items"]isKindOfClass:NSArray.class]?content[@"items"]:nil;
 if(children){
  BOOL related=TEStandaloneRelatedEntryID(ident);
  self.modules++;
  BOOL replyThread=conversation&&!related&&([ident hasPrefix:@"conversationthread-"]||[content[@"displayType"]isEqual:@"VerticalConversation"]);
  NSMutableArray *components=[NSMutableArray new];NSDictionary *showMore=nil;NSUInteger ordinal=0;
  for(id row in children){if(!self.remaining)break;NSDictionary *child=TEStandaloneDictionary(row),*wrapper=TEStandaloneDictionary(child[@"item"]),*item=[self item:TEStandaloneDictionary(wrapper[@"itemContent"])];if(!item)continue;
   NSDictionary *cursor=item[@"operation"][@"cursor"];
   if(replyThread){if(cursor){showMore=cursor;continue;}NSDictionary *tweet=item[@"item"][@"content"][@"tweet"];if(tweet)[components addObject:@{@"conversationTweetComponent":@{@"tweet":tweet}}];}
   else {NSString *childID=[child[@"entryId"]isKindOfClass:NSString.class]?child[@"entryId"]:[ident stringByAppendingFormat:@"-%lu",(unsigned long)ordinal];NSString *childSort=TEStandaloneIdentifier(child[@"sortIndex"])?child[@"sortIndex"]:TEStandaloneIdentifier(sort)?[[[NSDecimalNumber decimalNumberWithString:sort]decimalNumberBySubtracting:[NSDecimalNumber decimalNumberWithMantissa:ordinal exponent:0 isNegative:NO]]stringValue]:@"0";NSDictionary *tweet=item[@"item"][@"content"][@"tweet"];
    if(conversation&&tweet){self.independentRows++;childID=[@"conversationthread-independent-"stringByAppendingString:tweet[@"id"]];item=@{@"item":@{@"content":@{@"conversationThread":@{@"conversationComponents":@[@{@"conversationTweetComponent":@{@"tweet":tweet}}]}}}};}
    [self.entries addObject:@{@"entryId":childID,@"sortIndex":childSort,@"content":item}];}
   ordinal++;
  }
  if(replyThread&&components.count){NSMutableDictionary *thread=[@{@"conversationComponents":components}mutableCopy];if(showMore)thread[@"showMoreCursor"]=showMore;[self.entries addObject:@{@"entryId":ident,@"sortIndex":sort?:@"0",@"content":@{@"item":@{@"content":@{@"conversationThread":thread}}}}];}
  [self.seenEntries addObject:ident];return;
 }
 NSDictionary *item=[self item:TEStandaloneDictionary(content[@"itemContent"])?:content];if(!item)return;
 [self.seenEntries addObject:ident];[self.entries addObject:@{@"entryId":ident,@"sortIndex":[sort isKindOfClass:NSString.class]?sort:@"0",@"content":item}];
}
- (id)convert:(NSArray *)instructions timeline:(NSString *)timeline asArray:(BOOL)asArray conversation:(BOOL)conversation {
 if(![instructions isKindOfClass:NSArray.class])return nil;
 for(id row in instructions){NSDictionary *instruction=TEStandaloneDictionary(row);if(!instruction||!self.remaining)continue;
  if([instruction[@"type"]isEqual:@"TimelineAddToModule"]&&[instruction[@"moduleItems"]isKindOfClass:NSArray.class]){
   NSString *module=[instruction[@"moduleEntryId"]isKindOfClass:NSString.class]?instruction[@"moduleEntryId"]:@"module-continuation";
   NSString *sort=TEStandaloneIdentifier(instruction[@"sortIndex"])?instruction[@"sortIndex"]:[NSString stringWithFormat:@"%llu",9000000000000000000ULL-self.entries.count];
   NSUInteger priorIndex=NSNotFound;NSDictionary *prior=nil;
   for(NSUInteger i=0;i<self.entries.count;i++)if([self.entries[i][@"entryId"]isEqual:module]){priorIndex=i;prior=self.entries[i];break;}
   NSUInteger boundary=self.entries.count;[self.seenEntries removeObject:module];
   [self entry:@{@"entryId":module,@"sortIndex":sort,@"content":@{@"items":instruction[@"moduleItems"]}} conversation:conversation];
   if(prior&&self.entries.count==boundary+1){NSDictionary *added=self.entries.lastObject,*oldThread=prior[@"content"][@"item"][@"content"][@"conversationThread"],*newThread=added[@"content"][@"item"][@"content"][@"conversationThread"];
    if(oldThread&&newThread){NSMutableDictionary *thread=[oldThread mutableCopy];thread[@"conversationComponents"]=[oldThread[@"conversationComponents"]arrayByAddingObjectsFromArray:newThread[@"conversationComponents"]];if(newThread[@"showMoreCursor"])thread[@"showMoreCursor"]=newThread[@"showMoreCursor"];
     NSMutableDictionary *merged=[prior mutableCopy];merged[@"content"]=@{@"item":@{@"content":@{@"conversationThread":thread}}};self.entries[priorIndex]=merged;[self.entries removeLastObject];}
   }continue;
  }
  NSArray *entries=[instruction[@"entries"]isKindOfClass:NSArray.class]?instruction[@"entries"]:nil;if(!entries&&TEStandaloneDictionary(instruction[@"entry"]))entries=@[instruction[@"entry"]];for(id entry in entries)[self entry:entry conversation:conversation];}
 if(asArray)return self.arrayItems;
 NSMutableDictionary *objects=[@{@"tweets":self.tweets,@"users":self.users}mutableCopy];for(NSString *key in @[@"moments",@"cards",@"places",@"media",@"broadcasts",@"topics",@"lists"])objects[key]=@{};
 return @{@"globalObjects":objects,@"timeline":@{@"id":timeline?:@"Timeline-0",@"instructions":@[@{@"addEntries":@{@"entries":self.entries}}],@"responseObjects":@{@"feedbackActions":@{},@"immediateReactions":@{}}}};
}
@end
