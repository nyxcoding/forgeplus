"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$sendTen",
    version: "1.0.0",
    description: "Sends 10 messages instead of one or three",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "message",
            description: "The message to send 10 times",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    execute(ctx, [message]) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel");
        }
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        channel.send(message);
        return this.success(`Result: ${message}`);
    },
});
//# sourceMappingURL=sendTen.js.map