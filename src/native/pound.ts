import { ArgType, NativeFunction } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$£pound",
    version: "1.0.0",
    unwrap: true,
    description: "Shows your bank balance in the UK",
    args: [],
    output: ArgType.String,
    execute(ctx){
        const channel = ctx.channel
        if(!channel || !("send" in channel)){
            return this.error("Error: Invalid bank" as any)
        }

        channel.send("£0.00" as string)
        return this.success()
    }
})