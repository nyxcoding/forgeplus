import { ArgType, NativeFunction } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$eat",
    version: "Eat",
    unwrap: true,
    description: "Eat.",
    output: ArgType.String,
    execute(ctx){
        const channel = ctx.channel
        if(!channel || !("send" in channel)){
            return this.error("Invalid channel" as any)
        }
        channel.send("Well done! You ate food!" as string)
        return this.success()
    }
})