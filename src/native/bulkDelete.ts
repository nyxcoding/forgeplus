import { ArgType, NativeFunction, Return } from "@tryforge/forgescript"

export default new NativeFunction({
    name: "$bulkDelete",
    version: "1.0.0",
    description: "Bulk deletes a specified number of messages from the current channel",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "amount",
            description: "Number of messages to delete (max 100)",
            type: ArgType.Number,
            rest: false,
            required: true,
        },
    ],
    brackets: true,
    async execute(ctx, [amount]) {
        const channel = ctx.channel
        if (!channel || !("bulkDelete" in channel)) {
            return this.error("Invalid channel" as any)
        }

        const count = Math.min(Math.max(1, amount as number), 100)

        try {
            const deleted = await (channel as any).bulkDelete(count)
            return this.success(`Deleted ${deleted.size} messages`)
        } catch (error) {
            return this.error(`Failed to delete messages: ${error}` as any)
        }
    },
})