"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$£pound",
    version: "1.0.0",
    unwrap: true,
    description: "Shows your bank balance in the UK",
    args: [],
    output: forgescript_1.ArgType.String,
    execute(ctx) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Error: Invalid bank");
        }
        channel.send("£0.00");
        return this.success();
    }
});
//# sourceMappingURL=pound.js.map