"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
const forgescript_1 = require("@tryforge/forgescript");
exports.default = new forgescript_1.NativeFunction({
    name: "$extendedUser",
    version: "1.0.0",
    description: "Gets extended information about a user",
    unwrap: true,
    output: forgescript_1.ArgType.String,
    args: [
        {
            name: "userId",
            description: "The user ID to get info about (defaults to command author)",
            type: forgescript_1.ArgType.User,
            rest: false,
            required: false,
        },
    ],
    brackets: true,
    async execute(ctx, [user]) {
        const targetUser = user;
        const finalUser = targetUser || ctx.author;
        if (!finalUser) {
            return this.error("User not found");
        }
        const member = ctx.guild?.members?.cache?.get(finalUser.id);
        const info = [
            `Username: ${finalUser.username}`,
            `DisplayName: ${finalUser.displayName || finalUser.username}`,
            `ID: ${finalUser.id}`,
            `Bot: ${finalUser.bot ? "Yes" : "No"}`,
            `Created: <t:${Math.floor(finalUser.createdTimestamp / 1000)}:R>`,
        ];
        if (member) {
            info.push(`Joined: <t:${Math.floor(member.joinedTimestamp / 1000)}:R>`);
            info.push(`Roles: ${member.roles.cache.map(r => r.name).join(", ")}`);
            info.push(`Nickname: ${member.nickname || "None"}`);
        }
        return this.success(info.join("\n"));
    },
});
//# sourceMappingURL=extendedUser.js.map