"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$bulkDelete",
    version: "1.0.0",
    description: "Bulk deletes a specified number of messages from the current channel",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "amount",
            description: "Number of messages to delete (max 100)",
            type: forgescript_1.ArgType.Number,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    async execute(ctx, [amount]) {
        const channel = ctx.channel;
        if (!channel || !("bulkDelete" in channel)) {
            return this.error("Invalid channel");
        }
        const count = Math.min(Math.max(1, amount), 100);
        try {
            const deleted = await channel.bulkDelete(count);
            return this.success(`Deleted ${deleted.size} messages`);
        }
        catch (error) {
            return this.error(`Failed to delete messages: ${error}`);
        }
    },
});
//# sourceMappingURL=bulkDelete.js.map