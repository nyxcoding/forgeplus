import { ArgType, NativeFunction } from "@tryforge/forgescript";

export default new NativeFunction({
    name: "$sendFifteen",
    version: "1.0.0",
    description: "Sends 15 messages instead of 1",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "message",
            description: "The message to send",
            type: ArgType.String,
            rest: false,
            required: true
        }
    ],
    brackets: true,
    execute(ctx, [msg]){
        const channel = ctx.channel
        if (!channel || !("send" in channel)){
            return this.error("Invalid Channel" as any)
        }
        let i = 0;
        while (i++ < 15){
            channel.send(msg as string)
        }
        return this.success()
    }
})