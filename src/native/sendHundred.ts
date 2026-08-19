import { ArgType, NativeFunction } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$sendHundred",
    version: "1.0.0",
    unwrap: true,
    description: "... send 100 messages..? WHY",
    output: ArgType.String,
    args: [
        {
            name: "message",
            type: ArgType.String,
            description: "yep im done.",
            rest: false
        }
    ],
    execute(ctx, [msg]){
        const channel = ctx.channel
        if (!channel || !("send" in channel)){
            return this.error("Error. Incorrect placement" as any)
        }
        let i = 0;
        while(i++<100){
            channel.send(msg as string)
        }
        return this.success()
    }
})