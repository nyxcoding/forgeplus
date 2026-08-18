import { ArgType, NativeFunction, Return } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$sendThree",
    version: "1.0.0",
    description: "Sends three messages to the current channel",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "message1",
            description: "First message to send",
            type: ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    execute(ctx, [msg1]) {
        const channel = ctx.channel
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel" as any)
        }

        channel.send(msg1 as string)
        channel.send(msg1 as string)
        channel.send(msg1 as string)

        return this.success("Sent three messages")
    },
})