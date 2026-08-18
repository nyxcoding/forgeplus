"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$replyAll",
    version: "1.0.0",
    description: "Replies to multiple messages at once",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "messageIds",
            description: "Message IDs separated by ;",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true,
        },
        {
            name: "reply",
            description: "The reply content",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    async execute(ctx, [messageIds, reply]) {
        const channel = ctx.channel;
        if (!channel || !("messages" in channel)) {
            return this.error("Invalid channel");
        }
        const ids = messageIds.split(";").map(id => id.trim());
        let repliedCount = 0;
        for (const id of ids) {
            try {
                const message = await channel.messages.fetch(id);
                if (message) {
                    message.reply(reply);
                    repliedCount++;
                }
            }
            catch {
                // Skip messages that can't be fetched
            }
        }
        return this.success(`Replied to ${repliedCount} of ${ids.length} messages`);
    },
});
//# sourceMappingURL=replyAll.js.map