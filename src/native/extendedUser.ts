import { ArgType, NativeFunction, Return } from "@tryforge/forgescript"
import { User, GuildMember } from "discord.js"

export default new NativeFunction({
    name: "$extendedUser",
    version: "1.0.0",
    description: "Gets extended information about a user",
    unwrap: true,
    output: ArgType.String,
    args: [
        {
            name: "userId",
            description: "The user ID to get info about (defaults to command author)",
            type: ArgType.User,
            rest: false,
            required: false,
        },
    ],
    brackets: true,
    async execute(ctx, [user]) {
        const targetUser = user as User | null | undefined
        const finalUser = targetUser || ctx.author as User
        if (!finalUser) {
            return this.error("User not found" as any)
        }

        const member = ctx.guild?.members?.cache?.get(finalUser.id) as GuildMember | undefined

        const info = [
            `Username: ${finalUser.username}`,
            `DisplayName: ${finalUser.displayName || finalUser.username}`,
            `ID: ${finalUser.id}`,
            `Bot: ${finalUser.bot ? "Yes" : "No"}`,
            `Created: <t:${Math.floor(finalUser.createdTimestamp / 1000)}:R>`,
        ]

        if (member) {
            info.push(`Joined: <t:${Math.floor(member.joinedTimestamp! / 1000)}:R>`)
            info.push(`Roles: ${member.roles.cache.map(r => r.name).join(", ")}`)
            info.push(`Nickname: ${member.nickname || "None"}`)
        }

        return this.success(info.join("\n"))
    },
})