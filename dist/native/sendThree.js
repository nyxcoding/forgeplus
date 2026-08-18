"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$sendThree",
    version: "1.0.0",
    description: "Sends three messages to the current channel",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "message1",
            description: "First message to send",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    execute(ctx, [msg1]) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel");
        }
        channel.send(msg1);
        channel.send(msg1);
        channel.send(msg1);
        return this.success("Sent three messages");
    },
});
//# sourceMappingURL=sendThree.js.map