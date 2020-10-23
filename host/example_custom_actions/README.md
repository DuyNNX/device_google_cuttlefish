To try out the custom action config and action server in this path, set the
following build vars:

```
CVD_CUSTOM_ACTION_SERVERS += cuttlefish_example_action_server
CVD_CUSTOM_ACTION_CONFIG := device/google/cuttlefish/host/example_custom_actions/custom_action_config.json
```

See `device/google/cuttlefish/build/README.md` for more information.
