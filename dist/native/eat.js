"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$eat",
    version: "Eat",
    unwrap: true,
    description: "Eat.",
    output: forgescript_1.ArgType.String,
    execute(ctx) {
        const channel = ctx.channel;
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel");
        }
        channel.send("Well done! You ate food!");
        return this.success();
    }
});
//# sourceMappingURL=eat.js.map