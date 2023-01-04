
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
parent_dir=$1
sh ./copyright_fixer.sh $parent_dir "cpp" copyright_template_1.txt
sh ./copyright_fixer.sh $parent_dir "cc" copyright_template_1.txt
sh ./copyright_fixer.sh $parent_dir "h" copyright_template_1.txt
sh ./copyright_fixer.sh $parent_dir "java" copyright_template_1.txt
sh ./copyright_fixer.sh $parent_dir "proto" copyright_template_1.txt
sh ./copyright_fixer.sh $parent_dir "js" copyright_template_1.txt
sh ./copyright_fixer.sh $parent_dir "css" copyright_template_1.txt

#apply template 2 to these file extensions
sh ./copyright_fixer.sh $parent_dir "rs" copyright_template_2.txt
sh ./copyright_fixer.sh $parent_dir "go" copyright_template_2.txt

#apply template 3 to these file extensions
sh ./copyright_fixer.sh $parent_dir "html" copyright_template_3.txt

#apply template 4 to these file extensions
sh ./copyright_fixer.sh $parent_dir "xml" copyright_template_4.txt

#apply template 5 to these file extensions
sh ./copyright_fixer.sh $parent_dir "sh" copyright_template_5.txt
sh ./copyright_fixer.sh $parent_dir "bp" copyright_template_5.txt
sh ./copyright_fixer.sh $parent_dir "mk" copyright_template_5.txt