/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Android build system does not transitively propagate defines
// into dependent modules. The canonical approach to have a define
// which applies to all modules that include a header is to actually
// have the define in the header file (see b/131158292).
#if defined(__ANDROID_VENDOR__) && !defined(AUDIO_NO_SYSTEM_DECLARATIONS)
#define AUDIO_NO_SYSTEM_DECLARATIONS
#endif
