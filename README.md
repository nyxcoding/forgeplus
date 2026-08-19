# FORGEPLUS

The latest ForgeScript extension!

Version 1.0.0

# FUNCTIONS

| function | description | example |
|---|---|---|
| `$sendThree` | Sends something three times. | `$sendThree[Hello]` |
| `$sendTen` | Sends something ten times. | `$sendTen[Hello]` |
| `$replyAll` | Replies to multiple messages | `$replyAll[1,2,3;Hello]` |
| `$sendMessageTo` | Sends a message to a different channel | `$sendMessageTo[1,2,3;Hello]` |
| `$extendedUser` | Gets extended info of a user | `$extendedUser` or `$extendedUser[123456789]` |
| `$bulkDelete` | Deletes messages in bulk | `$bulkDelete[5]` |
| `$sendFifteen` | Sends something fifteen times | `$sendFifteen[Hello]` |
| `$sendMinusThree` | Sends something minus three times | `$sendMinusThree` |
| `$sendHundred` | Sends 100 messages | `$sendHundred[why did i make this]` |
| `$eat` | Eat! | `$eat` |
| `$£pound` | Shows your bank balance in the UK | `$£pound` |

# SETUP
To set up ForgePLUS, you need to run:
```bash
npm i https://github.com/nyxcoding/forgeplus
```

and in your index.ts/index.js file, you must have:
```javascript
const { ForgeClient, FunctionManager } = require("@tryforge/forgescript")

// client

FunctionManager.load(
    "ForgePLUS",
    path.join(
        path.dirname(require.resolve("forgeplus")),
        "native"
    )
)
// load commands and client login
```
This loads the events and allows for regular BotForge functions too.
