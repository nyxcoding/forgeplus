import { ArgType, NativeFunction, Return } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$replyAll",
    version: "1.0.0",
    description: "Replies to multiple messages at once",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "messageIds",
            description: "Message IDs separated by ;",
            type: ArgType.String,
            rest: false,
            required: true,
        },
        {
            name: "reply",
            description: "The reply content",
            type: ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    async execute(ctx, [messageIds, reply]) {
        const channel = ctx.channel
        if (!channel || !("messages" in channel)) {
            return this.error("Invalid channel" as any)
        }

        const ids = (messageIds as string).split(";").map(id => id.trim())
        let repliedCount = 0

        for (const id of ids) {
            try {
                const message = await (channel as any).messages.fetch(id)
                if (message) {
                    message.reply(reply as string)
                    repliedCount++
                }
            } catch {
                // Skip messages that can't be fetched
            }
        }

        return this.success(`Replied to ${repliedCount} of ${ids.length} messages`)
    },
})