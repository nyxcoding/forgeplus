"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$sendFifteen",
    version: "1.0.0",
    description: "Sends 15 messages instead of 1",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "message",
            description: "The message to send",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true
        }
    ],
    brackets: true,
    execute(ctx, [msg]) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Invalid Channel");
        }
        let i = 0;
        while (i++ < 15) {
            channel.send(msg);
        }
        return this.success();
    }
});
//# sourceMappingURL=sendFifteen.js.map