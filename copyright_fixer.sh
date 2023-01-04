# This script loops over all dot file in current folder and generate all mapped png and svg files with same file names
file_extension=$1
copyright_template_file=$2

default_year_pattern="YYYY"

#find all files that doesn't contain copyright word with specific  extension
all_file_names=`grep -riL "copyright" --include \*.$file_extension `

#loop over list of file names
for file_name in $all_file_names
do
   #extract file creation date
   creation_date=`git log --follow --format=%as --date default $file_name | tail -1`
   # extract file creation year fron the date
   year=`echo $creation_date | awk -F\- '{print $1}'`
   echo $file_name   $year

   #read input template file
   cat $copyright_template_file >> tempfile;
   #replace the "YYYY" from template with proper extracted year
   sed -i -e "s/$default_year_pattern/$year/g" tempfile


   #echo $tempfile
   #append modified copyright header to file with no copyright
   cat $file_name >> tempfile;
   mv tempfile $file_name;
done