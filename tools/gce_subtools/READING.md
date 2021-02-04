# Brief User Guide for GCE Python Sripts

## Usage that shows the features at the top level
````
usage:
   gcloud.py {create,new,delete,upload,launch_cvd,launch,stop_cvd,stop,ssh,emacs,help} [flags to subtools] -- [additional options for gcloud passed as is]

For more details, gcloud.py {create,new,delete,upload,launch_cvd,launch,stop_cvd,stop,ssh,emacs,help} -h

````

## Features
## Name Defaulting by an env variable
If DEFAULT_GCE_INSTANCE_NAME is set, no need to provide -instance
option every single time. If not, not providing the option will result in error.

## Create (== new), delete GCE instance
Can create, delete GCE instance as simple as:
 ```
 gcloud.py create
 gcloud.py delete
 ```

## ssh
Run commands over gcloud ssh
```
gcloud.py ssh -- ls -al ./bin
gcloud.py ssh -instance=my_instance -- touch .something
```

## selective upload
The following will upload only the host package:
```
gcloud.py upload -what=host
```

One or more of the three can be selectively uploaded: the images,
bootloader, and the host package.


## installing emacs and vim at one shot
When you miss the editors to inspect the log files, the script installs Emacs & Vim for you

## Remotely run cuttlefish & stop with any arbitrary set of arguments
```
gcloud.py launch -- --daemon --start_webrtc --base_instance_num=5 --verbosity=DEBUG
```

## Unrecognized commands will pass through to reach gcloud
For example, if we want ```gcloud compute instances list``` which is
not implemented in ```gcloud.py```, you can do:
```
gcloud.py compute instances list
```

All the subcommand that are not recognizable by ```gcloud.py``` are
simply passed to the gcloud CLI. So, you can use ```gcloud.py``` as if
it were ```gcloud```. By dothis, ```gcloud.py``` does not have to
implement all subcommands of ```gcloud``` but the user can enjoy every
single subcommand of ```gcloud```.
