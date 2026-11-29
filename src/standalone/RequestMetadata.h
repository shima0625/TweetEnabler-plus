#pragma once
#import <Foundation/Foundation.h>
static NSString *const TEStandaloneOriginalBodyKey=@"TEPlusOriginalBody";
static NSString *const TEStandaloneOriginalFileKey=@"TEPlusOriginalFile";
static NSURLRequest *TEStandaloneMarkFile(NSURLRequest *source,NSURL *file){if(!file.isFileURL)return source;NSMutableURLRequest *copy=[source mutableCopy];[NSURLProtocol setProperty:file forKey:TEStandaloneOriginalFileKey inRequest:copy];return copy;}
