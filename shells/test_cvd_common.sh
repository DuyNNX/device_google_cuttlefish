#!/bin/bash

function cf_home() {
  echo "$HOME/tmp/cf-home"
}

function clear_directories() {
  local test_home=$1
  for subdir in $(ls -1d ${test_home}/*); do
    echo cleaning $subdir
    local user_name=$USER
    if [[ -z $user_name ]]; then
      continue
    fi
    case $subdir/ in
      /home/$user_name/*) rm -fr ${subdir};;
      *) echo "can't delete ${subdir}";;
    esac
  done
}

function init() {
  cvd clear
  cvd kill-server
  local test_home="$HOME/tmp/cf-home"
  clear_directories "$test_home"
}

function verbose() {
  if [[ $1 == "verbose" ]] || [[ $1 == "yes" ]]; then
    echo ""
  else
    echo "> /dev/null 2>&1"
  fi
}
