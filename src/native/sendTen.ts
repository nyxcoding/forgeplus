import { ArgType, NativeFunction } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$sendTen",
    version: "1.0.0",
    description: "Sends 10 messages instead of one or three",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "message",
            description: "The message to send 10 times",
            type: ArgType.String,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    execute(ctx, [message]) {
        const channel = ctx.channel
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel" as any)
        }
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        channel.send(message as string)
        
        return this.success(`Result: ${message}`)
    },
})
