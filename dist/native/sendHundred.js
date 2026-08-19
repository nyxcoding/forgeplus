"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$sendHundred",
    version: "1.0.0",
    unwrap: true,
    description: "... send 100 messages..? WHY",
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "message",
            type: forgescript_1.ArgType.String,
            description: "yep im done.",
            rest: false
        }
    ],
    execute(ctx, [msg]) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Error. Incorrect placement");
        }
        let i = 0;
        while (i++ < 100) {
            channel.send(msg);
        }
        return this.success();
    }
});
//# sourceMappingURL=sendHundred.js.map