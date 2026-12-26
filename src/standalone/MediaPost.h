#pragma once
// Twitter 7.29.1's share extension posts text and image in one multipart
// statuses/update_with_media request. X no longer has that endpoint, so the
// image is uploaded first and the text is posted with the resulting media ID.
#import <Foundation/Foundation.h>
#import "LegacyPlan.h"
static BOOL TEMediaPostRequest(NSURLRequest *request){return [request.HTTPMethod isEqual:@"POST"]&&[request.URL.path hasSuffix:@"/statuses/update_with_media.json"];}
static NSData *TEMediaPostBody(NSURLRequest *request){
 const NSUInteger limit=16*1024*1024;
 NSData *body=[NSURLProtocol propertyForKey:TEStandaloneOriginalBodyKey inRequest:request]?:request.HTTPBody;
 if([body isKindOfClass:NSData.class]&&body.length)return body.length<=limit?body:nil;
 NSURL *file=[NSURLProtocol propertyForKey:TEStandaloneOriginalFileKey inRequest:request];
 if([file isKindOfClass:NSURL.class]&&file.isFileURL){NSNumber *size=nil;return [file getResourceValue:&size forKey:NSURLFileSizeKey error:NULL]&&size.unsignedLongLongValue<=limit?[NSData dataWithContentsOfURL:file]:nil;}
 NSInputStream *stream=request.HTTPBodyStream;if(!stream)return nil;
 NSMutableData *data=[NSMutableData data];uint8_t buffer[16384];NSInteger count;[stream open];
 while((count=[stream read:buffer maxLength:sizeof(buffer)])>0){[data appendBytes:buffer length:(NSUInteger)count];if(data.length>limit){[stream close];return nil;}}
 [stream close];return count<0?nil:data;
}
// name -> bytes of each part. Later parts with the same name replace earlier ones.
static NSDictionary *TEMediaPostParts(NSData *body,NSString *contentType){
 NSRange marker=[contentType?:@"" rangeOfString:@"boundary="];if(!body.length||marker.location==NSNotFound)return nil;
 NSString *boundary=[[contentType substringFromIndex:NSMaxRange(marker)]componentsSeparatedByString:@";"].firstObject;
 boundary=[boundary stringByTrimmingCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"\" "]];if(!boundary.length)return nil;
 NSData *delimiter=[[@"--" stringByAppendingString:boundary]dataUsingEncoding:NSUTF8StringEncoding],*end=[@"\r\n\r\n" dataUsingEncoding:NSUTF8StringEncoding];
 NSMutableDictionary *parts=[NSMutableDictionary dictionary];NSRange found=[body rangeOfData:delimiter options:0 range:NSMakeRange(0,body.length)];
 while(found.location!=NSNotFound){
  NSUInteger start=NSMaxRange(found);NSRange next=[body rangeOfData:delimiter options:0 range:NSMakeRange(start,body.length-start)];if(next.location==NSNotFound)break;
  NSRange split=[body rangeOfData:end options:0 range:NSMakeRange(start,next.location-start)];
  if(split.location!=NSNotFound){
   NSString *headers=[[NSString alloc]initWithData:[body subdataWithRange:NSMakeRange(start,split.location-start)] encoding:NSUTF8StringEncoding]?:@"";
   NSUInteger from=NSMaxRange(split),to=next.location;if(to>=from+2)to-=2; // the CRLF before the next delimiter
   NSRange name=[headers rangeOfString:@" name=\""];
   if(name.location!=NSNotFound){NSUInteger at=NSMaxRange(name);NSRange quote=[headers rangeOfString:@"\"" options:0 range:NSMakeRange(at,headers.length-at)];if(quote.location!=NSNotFound)parts[[headers substringWithRange:NSMakeRange(at,quote.location-at)]]=[body subdataWithRange:NSMakeRange(from,to>from?to-from:0)];}
  }
  found=next;
 }
 return parts;
}
static NSString *TEMediaPostImageType(NSData *data){
 const unsigned char *b=data.bytes;
 if(data.length>3&&b[0]==0x89&&b[1]=='P')return @"image/png";
 if(data.length>3&&b[0]=='G'&&b[1]=='I')return @"image/gif";
 return @"image/jpeg";
}
static NSString *TEMediaPostForm(NSDictionary *values){
 NSMutableArray *pairs=[NSMutableArray array];for(NSString *key in [values.allKeys sortedArrayUsingSelector:@selector(compare:)])[pairs addObject:[NSString stringWithFormat:@"%@=%@",TEStandaloneEncode(key),TEStandaloneEncode([values[key]description])]];
 return [pairs componentsJoinedByString:@"&"];
}
// INIT and FINALIZE carry a form body; APPEND carries the image segment.
static NSMutableURLRequest *TEMediaPostUpload(NSDictionary *command,NSData *segment,NSDictionary *session){
 NSString *form=TEMediaPostForm(command),*url=@"https://upload.x.com/i/media/upload.json";
 NSMutableURLRequest *request=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:segment?[url stringByAppendingFormat:@"?%@",form]:url] cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:60];
 request.HTTPMethod=@"POST";if(!TEStandaloneApplyWebSession(request,session))return nil;
 if(!segment){request.HTTPBody=[form dataUsingEncoding:NSUTF8StringEncoding];[request setValue:@"application/x-www-form-urlencoded" forHTTPHeaderField:@"Content-Type"];return request;}
 NSString *boundary=[@"TE" stringByAppendingString:[NSUUID.UUID.UUIDString stringByReplacingOccurrencesOfString:@"-" withString:@""]];NSMutableData *body=[NSMutableData data];
 [body appendData:[[NSString stringWithFormat:@"--%@\r\nContent-Disposition: form-data; name=\"media\"; filename=\"blob\"\r\nContent-Type: application/octet-stream\r\n\r\n",boundary]dataUsingEncoding:NSUTF8StringEncoding]];
 [body appendData:segment];[body appendData:[[NSString stringWithFormat:@"\r\n--%@--\r\n",boundary]dataUsingEncoding:NSUTF8StringEncoding]];
 request.HTTPBody=body;[request setValue:[@"multipart/form-data; boundary=" stringByAppendingString:boundary] forHTTPHeaderField:@"Content-Type"];return request;
}
// The equivalent statuses/update request, signed as the original account.
static NSURLRequest *TEMediaPostUpdate(NSURLRequest *source,NSDictionary *parts,NSString *mediaID){
 NSMutableDictionary *values=[NSMutableDictionary dictionaryWithObject:mediaID forKey:@"media_ids"];
 for(NSString *key in @[@"status",@"in_reply_to_status_id",@"possibly_sensitive"]){NSString *text=parts[key]?[[NSString alloc]initWithData:parts[key] encoding:NSUTF8StringEncoding]:nil;if(text.length)values[key]=text;}
 NSMutableURLRequest *update=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:@"https://api.twitter.com/1.1/statuses/update.json"] cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:60];
 update.HTTPMethod=@"POST";update.HTTPBody=[TEMediaPostForm(values)dataUsingEncoding:NSUTF8StringEncoding];
 [update setValue:[source valueForHTTPHeaderField:@"Authorization"] forHTTPHeaderField:@"Authorization"];[update setValue:@"application/x-www-form-urlencoded" forHTTPHeaderField:@"Content-Type"];return update;
}
