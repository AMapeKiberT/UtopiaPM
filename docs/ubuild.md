
##  UtopiaPM's ubuild.yaml files [UP TO DATE YET]
###  Properties

use % % to interact with the yaml file properties (like %name%) [ONLY GET]

`name` is the name of the package (string)

`version` is the version of the package (string)

`source` is the table that consists of:

- `type`: may be either `git` (git clone the source code) or `bin` (download compiled app) or `src` (download source code) (string)

- `args`: arguments to use with `git` type. for example cloning with `--recursive`  [OPTIONAL] (string)

- `url`: an URL link to git repository or any archive with the source code or compiled program (string)

`dependencies`: is an array that consists of dependencies (strings)
e.g
```yaml
dependencies:
	- "git"
```

`build` : is an array that consists of commands which are going to be executed by `sh` while compiling [NOT USED IF source:type IS `bin`]

`desktop`: pass either path to the desktop relatively to the build directory or by using a `|-` paste the file contents into yaml [OPTIONAL] (string)

`install` : is an array that consists of commands which are going to be executed by `sh` while installing

[custom commands for `install` and `uninstall`]
- `utoinstall`: installs the executable/app in its respectable directory [`-u` uninstall and perform clean]
SYNTAX:
```
utoinstall [options] [dir/executable]
```
e.g
```bash
utoinstall target/release/app bin
utoinstall build # this will install it as an app using the name property [the directory of the application (for example build) is passed]
utoinstall -u # uninstall pkg
```
- `utodesktop`: installs the .desktop file in its respectable directory. [may be passed as a string or a file path inside of the build dir]
SYNTAX:
```bash
utodesktop [variable/path]
```
```bash
utodesktop %desktop% # passing as string
utodesktop others/app.desktop # passing as path relatively to the build directory
```


`uninstall` : is an array that consts of commands which are going to be executed by `sh` when user wants to uninstall