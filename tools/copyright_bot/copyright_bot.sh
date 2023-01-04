
# Copyright 2021 Google Inc. All rights reserved.

# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at

#     http://www.apache.org/licenses/LICENSE-2.0

# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

#apply template 1 to these file extensions
sh ./copyright_fixer.sh "cpp" copyright_template_1.txt
sh ./copyright_fixer.sh "cc" copyright_template_1.txt
sh ./copyright_fixer.sh "h" copyright_template_1.txt
sh ./copyright_fixer.sh "java" copyright_template_1.txt
sh ./copyright_fixer.sh "proto" copyright_template_1.txt
sh ./copyright_fixer.sh "js" copyright_template_1.txt
sh ./copyright_fixer.sh "css" copyright_template_1.txt

#apply template 2 to these file extensions
sh ./copyright_fixer.sh "rs" copyright_template_2.txt
sh ./copyright_fixer.sh "go" copyright_template_2.txt

#apply template 3 to these file extensions
sh ./copyright_fixer.sh "html" copyright_template_3.txt

#apply template 4 to these file extensions
sh ./copyright_fixer.sh "xml" copyright_template_4.txt

#apply template 5 to these file extensions
sh ./copyright_fixer.sh "sh" copyright_template_5.txt
sh ./copyright_fixer.sh "bp" copyright_template_5.txt
sh ./copyright_fixer.sh "mk" copyright_template_5.txt