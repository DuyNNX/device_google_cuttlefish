#!/bin/bash

script_dir="$( dirname -- "${BASH_SOURCE[0]}"; )"
source $script_dir/test_cvd_common.sh
verbose=$1

init
group_name="my_group"
home0="$(cf_home)/cf0"
home1="$(cf_home)/cf1"

mkdir -p "${home0}"
mkdir -p "${home1}"

if [[ -z ${verbose} ]]; then
  HOME="${home0}" \
      cvd [--group_name="${group_name}"] start --daemon \
      --instance_nums=1 \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
  HOME="${home0}" \
      cvd [--group_name="${group_name}"] start --daemon \
      --instance_nums=1 \
      --report_anonymous_usage_stats=yes
fi

cvd fleet

if [[ -z ${verbose} ]]; then
  HOME="${home1}" \
      cvd [ --group_name="${group_name}" ] start --daemon \
      --instance_nums=2 \
      --report_anonymous_usage_stats=yes $(verbose) > /dev/null 2>&1
else
  HOME="${home1}" \
      cvd [ --group_name="${group_name}" ] start --daemon \
      --instance_nums=2 \
      --report_anonymous_usage_stats=yes $(verbose)
fi

cvd fleet
cvd kill-server
