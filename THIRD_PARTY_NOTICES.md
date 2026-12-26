# Third-party notices

TweetEnabler+ is distributed under the GNU General Public License version 3
(see LICENSE) from 0.3.7+shima.98. Releases up to 0.3.7+shima.97 remain under
the MIT License. The MIT notices below still apply to the code they cover.

## TweetEnabler 0.3.7 reconstruction

The Objective-C code in src/standalone/ reconstructs parts of TweetEnabler 0.3.7 from its distributed binary. Original author: himais0giiiin. The upstream package depiction identifies TweetEnabler as MIT licensed.

Upstream: https://cydia.himais0giiiin.com/depictions/com.himais0giiiin.twenabler.html
Analyzed original dylib SHA-256: d4e595c335d3ef32ed79ad23265436b88b6263f00095d3250179f292ec519dc1

MIT License

Original author attribution: himais0giiiin

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

This license covers the local correction source only. The upstream deb declares
MIT and credits himais0giiiin. Its declared metadata is retained; the unavailable
upstream LICENSE/source cannot be reconstructed from that declaration alone.

## TweetEnabler 1.0.1

src/PublicHTTP11.h and the fallback for a read-only `crypto` object in
HeaderRuntime/bootstrap.js come from TweetEnabler 1.0.1 by himais0giiiin
(https://github.com/himais0giiiin/TweetEnabler, commit dcc5165), which is
distributed under the GNU General Public License version 3 (see LICENSE).

## twscrape

BookmarkReference.h adapts twscrape API._gql_entries and API._get_cursor into Objective-C.
Source commit: 840a475944e19d3bfccff1d4a5ec0e3a723b0c61
Source: https://raw.githubusercontent.com/vladkens/twscrape/840a475944e19d3bfccff1d4a5ec0e3a723b0c61/twscrape/api.py

MIT License

Copyright (c) 2023 vladkens

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## TwitterAPIBridge

src/legacy5/ follows TwitterAPIBridge for the Twitter API v1 endpoints that
Twitter for iPhone 5.0.x calls and for the JSON shapes it expects (fields,
defaults, activity entries). No server code is included; the module answers
those requests on the device.

Author: Preloading
Source: https://github.com/Preloading/TwitterAPIBridge
License: GNU General Public License version 3 (see LICENSE)
