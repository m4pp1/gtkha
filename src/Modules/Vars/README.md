# Function
Global variables we can set/read from wherever we can bang.

No attempt is made to persist these to transients.ini, though that might be interesting.

# Dependencies
apt: none

Modules: none

# Config
## layout.yaml
Does not support nodes

## modules.ini
Define variables, along with their initial values using
```
[Vars]
Key1=Value1
Key2=Value2
```
Due to the way they are used, values should be 0 or 1 (ie. a 'set' value is non-zero)

# Bangs
Only current use is flags, so lets be explicit about that in the bang names
* !vars_flag_set VAR: set value to 1
* !vars_flag_clr VAR: set value to 0
* !vars_flag_is_set VAR: success if value is non-zero
* !vars_flag_is_clr VAR: success if value is zero
