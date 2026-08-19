import { ArgType, NativeFunction, Return } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$sendMessageTo",
    version: "1.0.0",
    description: "Sends a message to multiple channels at once",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "channels",
            description: "Channel IDs separated by ,",
            type: ArgType.String,
            rest: false,
            required: true,
        },
        {
            name: "message",
            description: "The message to send",
            type: ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    execute(ctx, [channelIds, message]) {
        const guild = ctx.guild
        if (!guild) {
            return this.error("This function can only be used in a server" as any)
        }

        const ids = (channelIds as string).split(",").map(id => id.trim())
        let sentCount = 0

        for (const id of ids) {
            const channel = guild.channels.cache.get(id)
            if (channel && "send" in channel) {
                channel.send(message as string)
                sentCount++
            }
        }

        return this.success(`Sent to ${sentCount} of ${ids.length} channels`)
    },
})