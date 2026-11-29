static pthread_mutex_t TERESTPolicyLock=PTHREAD_MUTEX_INITIALIZER;
static NSMutableSet *TEVerifiedRESTReads;
static NSArray *TEAuditReadPaths(void){return @[@"/1.1/blocks/list.json",@"/1.1/blocks/ids.json",@"/1.1/mutes/users/list.json",@"/1.1/mutes/users/ids.json",@"/1.1/friends/list.json",@"/1.1/followers/list.json",@"/1.1/lists/ownerships.json",@"/1.1/lists/memberships.json",@"/1.1/lists/subscriptions.json"];}
static NSString *TECanonicalRESTPath(NSString *path){return [path hasPrefix:@"/i/api/"]?[path substringFromIndex:6]:path;}
static BOOL TERESTNumericID(id item){if([item isKindOfClass:NSNumber.class]){if(CFGetTypeID((__bridge CFTypeRef)item)==CFBooleanGetTypeID())return NO;item=[item stringValue];}return [item isKindOfClass:NSString.class]&&[item length]>0&&[item length]<=24&&[item rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789"]invertedSet]].location==NSNotFound;}
static BOOL TEValidLegacyReadShape(NSString *path,id obj){
 if(![TEAuditReadPaths()containsObject:path]||![obj isKindOfClass:NSDictionary.class])return NO;
 NSString *key=[path hasSuffix:@"/ids.json"]?@"ids":[path hasPrefix:@"/1.1/lists/"]?@"lists":@"users";
 if(![obj[key]isKindOfClass:NSArray.class])return NO;
 for(id item in obj[key]){
  if([key isEqual:@"ids"]){if(!TERESTNumericID(item))return NO;}
  else {if(![item isKindOfClass:NSDictionary.class]||!TERESTNumericID(item[@"id_str"]?:item[@"id"]))return NO;if([key isEqual:@"users"]&&![item[@"screen_name"]isKindOfClass:NSString.class])return NO;if([key isEqual:@"lists"]&&![item[@"name"]isKindOfClass:NSString.class])return NO;}
 }return YES;
}
static void TEVerifyRESTRead(NSString *path){
 if(![TEAuditReadPaths()containsObject:path])return;pthread_mutex_lock(&TERESTPolicyLock);if(!TEVerifiedRESTReads)TEVerifiedRESTReads=[NSMutableSet set];[TEVerifiedRESTReads addObject:path];pthread_mutex_unlock(&TERESTPolicyLock);
}
static BOOL TEHasVerifiedRESTRead(NSString *path){
 pthread_mutex_lock(&TERESTPolicyLock);BOOL found=[TEVerifiedRESTReads containsObject:TECanonicalRESTPath(path)];pthread_mutex_unlock(&TERESTPolicyLock);return found;
}
