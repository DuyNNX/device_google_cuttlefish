package main

import (
	"bufio"
	"fmt"
	"os"
	"regexp"
)

// Equivalent to sed -e "s/\[([0-9]{1,3}(;[0-9]{1,2};?)*)?[mGK]//g"
//
// This will NOT work ./host-tool | uncolor_text
//
// This should be used on the texts on the web browser that was copied
// and pasted from the colored terminal output.
func EraseColorFormatSubstrings(str string) string {
	color_pattern := `\[([0-9]{1,3}(;[0-9]{1,2};?)*)?[mGK]`
	re := regexp.MustCompile(color_pattern)
	return re.ReplaceAllString(str, "")
}

func main() {
	scanner := bufio.NewScanner(os.Stdin)
	for scanner.Scan() {
		line := scanner.Text()
		fmt.Println(EraseColorFormatSubstrings(line))
	}
	if err := scanner.Err(); err != nil {
		fmt.Fprintln(os.Stderr, "Error reading from stdin:", err)
	}
}
