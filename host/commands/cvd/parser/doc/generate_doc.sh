# This script loops over all dot file in current folder and generate all mapped png and svg files with same file names
all_dot_file_names=`ls -1 *.dot | sed -e 's/\.dot$//'`
for file_name in $all_dot_file_names
do
   echo $file_name
   dot -Tpng $file_name.dot > $file_name.png;  dot -Tsvg $file_name.dot > $file_name.svg
done