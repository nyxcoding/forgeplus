"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$sendMessageTo",
    version: "1.0.0",
    description: "Sends a message to multiple channels at once",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "channels",
            description: "Channel IDs separated by ;",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true,
        },
        {
            name: "message",
            description: "The message to send",
            type: forgescript_1.ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    execute(ctx, [channelIds, message]) {
        const guild = ctx.guild;
        if (!guild) {
            return this.error("This function can only be used in a server");
        }
        const ids = channelIds.split(";").map(id => id.trim());
        let sentCount = 0;
        for (const id of ids) {
            const channel = guild.channels.cache.get(id);
            if (channel && "send" in channel) {
                channel.send(message);
                sentCount++;
            }
        }
        return this.success(`Sent to ${sentCount} of ${ids.length} channels`);
    },
});
//# sourceMappingURL=sendMessageTo.js.map