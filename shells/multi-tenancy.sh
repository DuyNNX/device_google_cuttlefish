#!/bin/bash

script_dir="$( dirname -- "${BASH_SOURCE[0]}"; )"
source $script_dir/test_cvd_common.sh
verbose=$1

init
group_name="my_group"

if [[ -z ${verbose} ]]; then
      cvd [--group_name="${group_name}1"] start --daemon \
      --instance_nums=1,5,5 \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
      cvd [--group_name="${group_name}1"] start --daemon \
      --instance_nums=1,5,5 \
      --report_anonymous_usage_stats=yes
fi

cvd fleet

if [[ -z ${verbose} ]]; then
      cvd [--group_name="${group_name}1"] start --daemon \
      --instance_nums=1,5,7 \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
      cvd [--group_name="${group_name}1"] start --daemon \
      --instance_nums=1,5,7 \
      --report_anonymous_usage_stats=yes
fi

cvd fleet

if [[ -z ${verbose} ]]; then
      cvd [ --group_name="${group_name}2" ] start --daemon \
      --instance_nums=2,6 \
      --report_anonymous_usage_stats=yes $(verbose) > /dev/null 2>&1
else
      cvd [ --group_name="${group_name}2" ] start --daemon \
      --instance_nums=2,6 \
      --report_anonymous_usage_stats=yes $(verbose)
fi

cvd fleet
cvd kill-server
