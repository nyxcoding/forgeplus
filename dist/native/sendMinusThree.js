"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$sendMinusThree",
    version: "1.0.0",
    description: "Sends negative one messages?",
    unwrap: true,
    args: [],
    output: forgescript_1.ArgType.String,
    brackets: false,
    async execute(ctx) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel");
        }
        await channel.delete(3);
        return this.success();
    }
});
//# sourceMappingURL=sendMinusThree.js.map