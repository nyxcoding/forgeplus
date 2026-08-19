import { ArgType, NativeFunction } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$sendMinusThree",
    version: "1.0.0",
    description: "Sends negative one messages?",
    unwrap: true,
    args: [],
    output: ArgType.String,
    brackets: false,
    async execute(ctx){
        const channel =  ctx.channel
        if (!channel || !("send" in channel)) {
            return this.error("Invalid channel" as any)
        }
        await (channel as any).delete(3)
        return this.success()
    }
})