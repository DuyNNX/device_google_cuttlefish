## Custom Actions

To add custom actions to the WebRTC control panel, create a custom action config
file in your virtual device product makefile directory, then set the build
variable `CVD_CUSTOM_ACTION_CONFIG`. For example:

```
CVD_CUSTOM_ACTION_CONFIG := device/[company]/[virtual device]/my_custom_action_config.json
```

TODO(b/171709037): Add documentation to source.android.com

See https://source.android.com/setup/create/cuttlefish-control-panel for
detailed information about the format of the config file.
