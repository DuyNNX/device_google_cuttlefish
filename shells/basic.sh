#!/bin/bash

script_dir="$( dirname -- "${BASH_SOURCE[0]}"; )"
source $script_dir/test_cvd_common.sh
verbose=$1

init

if [[ -z ${verbose} ]]; then
  cvd start --daemon \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
  cvd start --daemon \
      --report_anonymous_usage_stats=yes
fi

cvd fleet

if [[ -z ${verbose} ]]; then
  cvd start --daemon --instance_nums=2 \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
  cvd start --daemon --instance_nums=2 \
      --report_anonymous_usage_stats=yes
fi

cvd fleet
cvd kill-server

