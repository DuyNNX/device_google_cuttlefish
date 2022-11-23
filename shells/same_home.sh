#!/bin/bash

script_dir="$( dirname -- "${BASH_SOURCE[0]}"; )"
source $script_dir/test_cvd_common.sh
verbose=$1

init
home="$(cf_home)/cf0"
mkdir -p "${home}"

if [[ -z ${verbose} ]]; then
  HOME="${home}" \
      cvd [--device_name my_cvd-1 ] start --daemon \
      --instance_nums=1 \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
  HOME="${home}" \
      cvd [--device_name my_cvd-1 ] start --daemon \
      --instance_nums=1 \
      --report_anonymous_usage_stats=yes
fi

if (( $? != 0 )); then
  exit 100
fi

cvd fleet

if [[ -z ${verbose} ]]; then
  HOME="${home}" \
      cvd [--device_name my_cvd-2 ] start --daemon \
      --instance_nums=2 \
      --report_anonymous_usage_stats=yes > /dev/null 2>&1
else
  HOME="${home}" \
      cvd [--device_name my_cvd-2 ] start --daemon \
      --instance_nums=2 \
      --report_anonymous_usage_stats=yes

fi

if (( $? == 0 )); then
  exit 10
fi

cvd fleet
cvd kill-server
