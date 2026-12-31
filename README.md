# AntiBB
Prevents the game from loading bb64.dll (NCGuard SDK). Used to be able to just hook LdrLoader or delete the dll but AION2 is trying to make it more integral for operation, currently has a starter hook that just returns true saying it was loaded. Future builds may require more work as this is a very lazy check they put in..

## Currently Targeting
- BNSR.exe
- AION2.exe
