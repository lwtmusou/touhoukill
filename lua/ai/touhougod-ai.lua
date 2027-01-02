--神八云紫
--[界线]
sgs.ai_skill_cardask["@jiexiandamage"] = function(self, data)
	local target=data:toDamage().to
	local damage = data:toDamage()
	if not self:isFriend(target) then return "." end
	local isSlash = true
	if not damage.card or not damage.card:isKindOf("Slash") then
		isSlash = false
	end
	if self:needToLoseHp(target, damage.from, isSlash, true)
	or self:getDamagedEffects(target, damage.from, isSlash) then
		return "."
	end
	if damage.damage == 1 then
		if not target:isWounded() then
			local overflow = false
			if target:objectName() == self.player:objectName() then
				overflow = self:getOverflow()+1 >0
			else
				overflow = self:getOverflow() >1
			end
			if not overflow then
				return "."
			end
		end
	end

	local cards=sgs.QList2Table(self.player:getCards("hes"))
	local ecards={}
	for _,card in pairs(cards) do
		if card:getSuit()==sgs.Card_Heart then
			table.insert(ecards,card)
		end
	end

	if #ecards==0 then return "." end
	self:sortByKeepValue(ecards)
	return "$" .. ecards[1]:getId()
end
sgs.ai_skill_cardask["@jiexianrecover"] = function(self, data)
	local target=data:toPlayer()
	if not self:isEnemy(target) then return "." end
	cards =self.player:getCards("hes")
	cards=sgs.QList2Table(cards)
	ecards={}
	for _,card in pairs(cards) do
		if card:getSuit()==sgs.Card_Spade then
			table.insert(ecards,card)
		end
	end

	if #ecards==0 then return "." end
	self:sortByCardNeed(ecards)
	return "$" .. ecards[1]:getId()
end
sgs.jiexian_suit_value = {
	spade = 6,
	heart = 6
}
sgs.ai_cardneed.jiexian = function(to, card, self)
	return card:getSuit()==sgs.Card_Heart or card:getSuit()==sgs.Card_Spade
end
sgs.ai_choicemade_filter.cardResponded["@jiexiandamage"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		local target =player:getTag("jiexian_target"):toPlayer()
		if not target then return end
		sgs.updateIntention(player, target, -80)
	end
end
sgs.ai_choicemade_filter.cardResponded["@jiexianrecover"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		local target =player:getTag("jiexian_target"):toPlayer()
		if not target then return end
		sgs.updateIntention(player, target, 80)
	end
end
-- [界线] 自定义了 cost：直接 askForCard 出 ♥/♠ 牌，不走 askForSkillInvoke，
-- 所以没有 ai_skill_invoke.jiexian 的询问点；AI 全部由上面两个
-- @jiexiandamage / @jiexianrecover 的 ai_skill_cardask 决定是否出牌。

--神 蕾米莉亚·斯卡蕾特
--[昼夜]
sgs.ai_skill_invoke.zhouye =  true

--[红雾]
local hongwu_skill = {}
hongwu_skill.name = "hongwu"
table.insert(sgs.ai_skills, hongwu_skill)
function hongwu_skill.getTurnUseCard(self)
	if self.player:getMark("@ye")>0 then return nil end
	local handcards = sgs.QList2Table(self.player:getCards("hes"))
	if #handcards==0 then return nil end
	self:sortByUseValue(handcards)
	local hearts={}
	local diamonds={}
	for _,c in pairs(handcards) do
		if c:getSuit()== sgs.Card_Heart then
			table.insert(hearts,c)
		elseif c:getSuit()== sgs.Card_Diamond then
			table.insert(diamonds,c)
		end
	end
	if #hearts + #diamonds<2 then return nil end
	local use_cards={}
	if #diamonds>0 then
		local n1=1
		while (#use_cards < #diamonds and #use_cards<2)do
			table.insert(use_cards,diamonds[n1]:getId())
			n1=n1+1
		end
	end
	if #use_cards<2  then
		local n2=1
		while (#use_cards<2)do
			table.insert(use_cards,hearts[n2]:getId())
			n2=n2+1
		end
	end
	return sgs.Card_Parse("@HongwuCard=" .. table.concat(use_cards, "+") )
end
sgs.ai_skill_use_func.HongwuCard=function(card,use,self)
	use.card = card
end
sgs.ai_use_priority.HongwuCard = 7.6
sgs.ai_cardneed.hongwu = function(to, card, self)
	return card:isRed()
end

--[神枪]
local shenqiang_skill = {}
shenqiang_skill.name = "shenqiang"
table.insert(sgs.ai_skills, shenqiang_skill)
function shenqiang_skill.getTurnUseCard(self)
	if self.player:getMark("@ye")==0 then return nil end
	local handcards = sgs.QList2Table(self.player:getCards("hes"))
	if #handcards==0 then return nil end
	self:sortByUseValue(handcards)
	reds={}
	for _,c in pairs(handcards) do
		if c:getSuit()==sgs.Card_Heart or c:isKindOf("Weapon") then
			table.insert(reds,c)
		end
	end
	if #reds==0 then return nil end
	return sgs.Card_Parse("@ShenqiangCard=" .. reds[1]:getId())
end
sgs.ai_skill_use_func.ShenqiangCard = function(card, use, self)
		if #self.enemies==0 then return false end
		self:sort(self.enemies,"hp")
		local enemies = sgs.reverse(self.enemies)
		local target
		for _,p in pairs (enemies)do
			local fakeDamage=sgs.DamageStruct()
			fakeDamage.card=nil
			fakeDamage.nature= sgs.DamageStruct_Normal
			fakeDamage.damage=1
			fakeDamage.from=self.player
			fakeDamage.to=p
			if self:touhouNeedAvoidAttack(fakeDamage,self.player,p) then
				target = p
			end
		end
		if target then
			use.card = card
			if use.to then
				use.to:append(target)
				if use.to:length() >= 1 then return end
			end
		end
end
sgs.ai_cardneed.shenqiang = function(to, card, self)
	return card:getSuit()==sgs.Card_Heart or card:isKindOf("Weapon")
end
sgs.ai_use_priority.ShenqiangCard = 7.6

--[夜王]
sgs.ai_damageInflicted.yewang=function(self,damage)
	if damage.to:getMark("@ye") then
		damage.damage=damage.damage-1
	end
	return damage
end

--神 琪露诺
--[冰封]
sgs.ai_skill_invoke.bingfeng =  true
sgs.ai_damageCaused.bingfeng = function(self, damage)
	if damage.card then
		if  damage.to:getMark("@ice") > 0 then
			damage.damage = math.max(0, damage.damage -1)
		end
	end
	return damage
end
--[武神]
sgs.ai_skill_invoke.wushen =  true

-- 神 灵乌路空
--[失控]
sgs.ai_skill_invoke.shikong =  true
sgs.ai_cardneed.shikong = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  (not to:getWeapon() and  getCardsNum("Weapon",to,self.player)<1 and card:isKindOf("Weapon"))
		or (not to:getOffensiveHorse() and  getCardsNum("OffensiveHorse",to,self.player)<1 and card:isKindOf("OffensiveHorse"))
	end
end

function SmartAI:isShikongTarget(to, card, self)

end
--[熔毁]
sgs.ai_skill_invoke.ronghui =  true
--[聚变]
sgs.ai_skill_invoke.jubian =  true
--[恒星]
sgs.ai_skill_invoke.hengxing =  true

-- 神 伊吹萃香
--[萃想]
sgs.ai_skill_askforag.cuixiang = function(self, card_ids)
	local ids = card_ids
	local cards = {}
	for _, id in ipairs(ids) do
		table.insert(cards, sgs.Sanguosha:getCard(id))
	end
	local needcards ={}
	for _, card in ipairs(cards) do
		if self.player:hasSkill("xuying") and sgs.ai_cardneed.xuying(self.player, card, self) then
			return card:getEffectiveId()
		end
		if sgs.dynamic_value.damage_card[card:getClassName()] then
			table.insert(needcards, card)
		end

		if card:isKindOf("Peach") then
			lord = self.room:getLord()
			if lord and lord:isAlive() and self:isFriend(lord) and not self.player:isLord() then
				table.insert(needcards, card)
			end
		end
		if card:isKindOf("ExNihilo") then
			table.insert(needcards, card)
		end
		if card:isKindOf("Weapon") and self:getCardsNum("Weapon")==0 then
			table.insert(needcards, card)
		end
		if card:isKindOf("Armor") and not card:isKindOf("SilverLion")
		and self:getCardsNum("Armor")==0 then
			table.insert(needcards, card)
		end
	end

	if #needcards>0 then
		self:sortByCardNeed(needcards)
		return needcards[#needcards]:getEffectiveId()
	end
	self:sortByCardNeed(cards)
	return cards[#cards]:getEffectiveId()
end
sgs.ai_skill_invoke.cuixiang =  true

--[虚影]
sgs.ai_skill_discard.xuying = sgs.ai_skill_discard.gamerule
sgs.ai_cardneed.xuying = function(to, card, self)
	return getCardsNum("Jink", to, self.player) <2
	 and card:isKindOf("Jink")
end

-- 神 芙兰朵露·斯卡雷特
--[狂宴]
sgs.ai_skill_invoke.kuangyan = function(self,data)
	if self.player:getMark("@kinki")>0 then return true end
	current=self.room:getCurrent()
	if current and self:isFriend(current) and current:getHp()<3 then
		return false
	end
	return true
end
sgs.ai_slash_prohibit.kuangyan = function(self, from, to, card)
	if to:hasSkill("kuangyan")  and to:getHp()==1 then
		local current=self.room:getCurrent()
		if  current and current:isAlive()  and self:isEnemy(current,to)  then
			if self:isFriend(from,to) then
				return false
			else
				return true
			end
		end
	end
	return false
end

--[毁灭]
local huimie_skill = {}
huimie_skill.name = "huimie"
table.insert(sgs.ai_skills, huimie_skill)
function huimie_skill.getTurnUseCard(self)
	if self.player:hasUsed("HuimieCard") then return nil end
	return sgs.Card_Parse("@HuimieCard=.")
end
sgs.ai_skill_use_func.HuimieCard = function(card, use, self)
		self:sort(self.enemies,"hp",true)
		local targets={}
		for _, p in ipairs(self.enemies) do
			if not p:isChained()  then
				local fakeDamage=sgs.DamageStruct()
				fakeDamage.card=nil
				fakeDamage.nature= sgs.DamageStruct_Fire
				fakeDamage.damage=1
				fakeDamage.from=self.player
				fakeDamage.to=p
				local isEffective = self:touhouNeedAvoidAttack(fakeDamage, self.player, p)
				if not isEffective then continue end
				table.insert(targets,p)
			end
		end
		if #targets == 0 then
			for _, p in ipairs(self.enemies) do
				if p:isChained()  then
					local fakeDamage=sgs.DamageStruct()
					fakeDamage.card=nil
					fakeDamage.nature= sgs.DamageStruct_Fire
					fakeDamage.damage=1
					fakeDamage.from=self.player
					fakeDamage.to=p
					local isEffective = self:touhouNeedAvoidAttack(fakeDamage, self.player, p)
					if not isEffective then continue end
					table.insert(targets,p)
				end
			end
		end

		if #targets >0 then
			use.card = card
			if use.to then
				use.to:append(targets[1])
				if use.to:length() >= 1 then return end
			end
		end
end

--[禁果]
--function SmartAI:isWeak
sgs.ai_skill_discard.jinguo = function(self, discard_num, min_num, optional, include_equip)
	if optional then
		return {}
	end
	local flag = "hs"
	local equips = self.player:getEquips()
	if include_equip and not (equips:isEmpty() or self.player:isJilei(equips:first())) then flag = flag .. "e" end
	local cards = self.player:getCards(flag)
	local to_discard = {}
	cards = sgs.QList2Table(cards)
	local aux_func = function(card)
		local place = self.room:getCardPlace(card:getEffectiveId())
		if place == sgs.Player_PlaceEquip then
			if card:isKindOf("SilverLion") then
				local players = self.room:getOtherPlayers(self.player)
				for _,p in sgs.qlist(players) do
					local blade = p:getWeapon()
					if blade and blade:isKindOf("GudingBlade") then
						if p:inMyAttackRange(self.player) then
							if self:isEnemy(p, self.player) then
								return 6
							end
						else
							break --因为只有一把古锭刀，检测到有人装备了，其他人就不会再装备了，此时可跳出检测。
						end
					end
				end
				if self.player:isWounded() then
					return -2
				end
			elseif card:isKindOf("Weapon") and self.player:getHandcardNum() < discard_num + 2 and not self:needKongcheng() then return 0
			elseif card:isKindOf("OffensiveHorse") and self.player:getHandcardNum() < discard_num + 2 and not self:needKongcheng() then return 0
			elseif card:isKindOf("OffensiveHorse") then return 1
			elseif card:isKindOf("Weapon") then return 2
			elseif card:isKindOf("DefensiveHorse") then return 3
			elseif card:isKindOf("Armor") then
				return 4
			end
		elseif self:hasSkills(sgs.lose_equip_skill) then
			return 5
		else
			return 0
		end
		return 0
	end
	local compare_func = function(a, b)
		if aux_func(a) ~= aux_func(b) then return aux_func(a) < aux_func(b) end
		return self:getKeepValue(a) < self:getKeepValue(b)
	end

	table.sort(cards, compare_func)
	local least = min_num
	if discard_num - min_num > 1 then
		least = discard_num -1
	end
	for _, card in ipairs(cards) do
		if not self.player:isJilei(card) then
			table.insert(to_discard, card:getId())
		end
		if #to_discard >= discard_num then
			break
		end
	end
	return to_discard
end

-- 神 十六夜咲夜
local function shijian_attack(self)
	for _,p in pairs (self.enemies) do
		if self:isWeak(p) and self:canAttack(p) then
			return true
		end
	end
	return false
end
--[时操]
sgs.ai_skill_invoke.shicao =  true
--[时停]
sgs.ai_skill_invoke.shiting = function(self,data)
	local current = self.room:getCurrent()
	local nexter =  self.room:nextPlayer(current) --current:getNextAlive()
	--shicao_find_adjacent(self.room,self.player)
	--if nexter:hasSkill("changshi") then return true end
	if self.player:objectName()== nexter:objectName() then
		return true
	end
	if self:isWeak(self.player) then return true end
	return shijian_attack(self)
end
--[幻在]
sgs.ai_skill_invoke.huanzai = function(self,data)
	if self.player:getMark("@clock") > 0 then return false end
	if self:isWeak(self.player) then return true end
	return shijian_attack(self)
end
--[伤魂]
sgs.ai_skill_invoke.shanghun = function(self,data)
	if self.player:getMark("@clock") > 0 then return false end
	if self:isWeak(self.player) then return true end
	return shijian_attack(self)
end

--神 魂魄妖梦
--[半灵]
sgs.ai_skill_choice.banling_plus=function(self, choices)
	local x=self.player:getLingHp()
	local y=self.player:getRenHp()
	if x > y then
		return "rentili"
	end
	return "lingtili"
end

sgs.ai_skill_choice.banling_minus=function(self, choices)
	local x=self.player:getLingHp()
	local y=self.player:getRenHp()
	if x > y then
		return  "lingtili"
	end
	return "rentili"
end

--[人鬼]
--function getBestHp(player)
sgs.ai_skill_invoke.rengui = true
sgs.ai_skill_playerchosen.renguidiscard = function(self, targets)
	target_table = sgs.QList2Table(targets)
	if #target_table==0 then return nil end
	self:sort(target_table, "handcard")
	for _,target in pairs(target_table) do
		if self:isEnemy(target) then
			return target
		end
	end
	return nil
end
sgs.ai_skill_playerchosen.renguidraw = function(self, targets)
	self:sort(self.friends,"handcard")
	return self.friends[1]
end
sgs.ai_playerchosen_intention.renguidraw = -60
sgs.ai_playerchosen_intention.renguidiscard = 60

--神 铃仙·优昙华院·因幡
--[凝视]
sgs.ai_skill_invoke.ningshi =  true

--[高傲]
sgs.ai_trick_prohibit.gaoao = function(self, from, to, card)
	if not card:isKindOf("DelayedTrick")  then return false end
	if self:isFriend(from,to) then return false end
	--回合内可能被【船难】【葛笼】
	return to:getPhase() == sgs.Player_NotActive
end

sgs.ai_skill_property.gaoao = { effect = {{"AntiDrawEffect"}},
	trigger =       {{"NotActive"}},
	target =        {{"SkillOwner"}},
}

--神 东风谷早苗
--[神授]
--sgs.ai_card_intention.Slash
sgs.ai_skill_choice.shenshou=function(self, choices)
	local x=self.player:getTag("shenshou_x"):toInt()
	local y=self.player:getTag("shenshou_y"):toInt()
	local z=self.player:getTag("shenshou_z"):toInt()
	local target=self.player:getTag("shenshou_target"):toPlayer()
	local e={}
	local e1={}
	for _,p in sgs.qlist(self.room:getOtherPlayers(target)) do
		if not self:isFriend(p) and target:inMyAttackRange(p) then
			table.insert(e,p)
			if target:canSlash(p,nil,true) then
				table.insert(e1,p)
			end
		end
	end
	if z>0 then
		return "shenshou_draw"
	end
	if y>0 then
		if #e>0 then return "shenshou_obtain" end
	end
	if x>0 then
		if #e1>0 then return "shenshou_slash" end
	end
	return "cancel"
end
local shenshou_skill = {}
shenshou_skill.name = "shenshou"
table.insert(sgs.ai_skills, shenshou_skill)
function shenshou_skill.getTurnUseCard(self)
	if self.player:hasUsed("ShenshouCard") then return nil end
	local handcards = sgs.QList2Table(self.player:getHandcards())
	self:sortByUseValue(handcards)
	local cards={}
	for _,card in pairs (handcards) do
		if card:getNumber()<10 and card:getNumber()>4 then
			table.insert(cards,card)
		end
	end
	for _,card in pairs (handcards) do
		if (card:isKindOf("Slash") or card:getSuit()==sgs.Card_Spade)and not table.contains(cards,card) then
			table.insert(cards,card)
		end
	end
	if #cards>0 then
		sgs.ai_use_priority.ShenshouCard = 9.2
		return sgs.Card_Parse("@ShenshouCard=" .. cards[1]:getEffectiveId() )
	end
	if #handcards>0 then
		if #handcards == 1 then
			sgs.ai_use_priority.ShenshouCard = 9.2
		end
		return sgs.Card_Parse("@ShenshouCard=" .. handcards[1]:getEffectiveId())
	end
	return nil
end
sgs.ai_skill_use_func.ShenshouCard = function(card, use, self)
		self:sort(self.friends_noself,"handcard")
		if #self.friends_noself >0 then
			use.card = card
			if use.to then
				use.to:append(self.friends_noself[1])
				if use.to:length() >= 1 then return end
			end
		end
end
sgs.ai_skill_playerchosen.shenshou = function(self, targets)
	targets=sgs.QList2Table(targets)
	self:sort(targets,"hp")
	local shenshou
	for _,p in pairs(targets) do
		if self:isEnemy(p) then
			shenshou=p
		end
	end
	if shenshou then
		return shenshou
	end
	return nil
end
sgs.shenshou_suit_value = {
	spade = 5
}
sgs.ai_playerchosen_intention.shenshou = 40
sgs.ai_use_value.ShenshouCard = 9.2
sgs.ai_use_priority.ShenshouCard = 0.2
sgs.ai_cardneed.shenshou = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  card:isKindOf("Slash") or card:getSuit()==sgs.Card_Spade
		or (card:getNumber()>4 and card:getNumber()<9)
	end
end

--神 博丽灵梦
--[异变]
--只涉及静态技能的亮身份。其他技能则无脑发技能并亮身份。
sgs.ai_skill_invoke.yibian =function(self,data)
	for _,skill in sgs.qlist(self.player:getSkillList()) do
		if (skill:getShowType() == "static" and not skill:isAttachedLordSkill()) then
			return true
		end
	end
	return false
end
--[退治]
sgs.ai_skill_playerchosen.tuizhi = function(self, targets)
	for _,p  in sgs.qlist(targets) do
		if self:isEnemy(p) then
			return p
		end
	end
	return nil
end
-- 退治选人: 选敌人为偏敌意
sgs.ai_playerchosen_intention.tuizhi = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_cardneed.tuizhi = function(to, card, self)
	return card:getSuit() == sgs.Card_Heart
end

--神 四季映姬·夜摩仙那度
--[劝诫]
sgs.ai_skill_invoke.quanjie = function(self,data)
	local target=data:toPlayer()
	if self:isEnemy(target) then
		if target:getHandcardNum()<5 then
			for _,p in sgs.qlist(self.room:getAlivePlayers()) do
				if self:isFriend(p) and self:isWeak(p) and target:inMyAttackRange(p) then
					return true
				end
			end
		end
	end
	return false
end
sgs.ai_skill_cardask["@quanjie-discard"] = function(self, data)
	local num = getCardsNum("Slash", self.player, self.player)
	if num < 2 then return "." end
	local slashes = {}
	for _,c in sgs.qlist(self.player:getCards("hs")) do
		if c:isKindOf("Slash") then
			table.insert(slashes, c)
		end
	end
	if #slashes > 0 then
		self:sortByKeepValue(slashes)
		return "$" .. slashes[1]:getId()
	end
	return "."
end

--[断罪]
sgs.ai_skill_invoke.duanzui = true

--神 红美铃
--[华想]
local huaxiang_skill = {}
huaxiang_skill.name = "huaxiang"
table.insert(sgs.ai_skills, huaxiang_skill)
huaxiang_skill.getTurnUseCard = function(self)
	local current = self.room:getCurrent()
	if not current or current:isDead() or current:getPhase() == sgs.Player_NotActive then return end

	local cards = self.player:getCards("hs")
	--cards=self:touhouAppendExpandPileToList(self.player,cards)
	local validCards = {}
	for _,c in sgs.qlist(cards) do
		local can = true
		for _,id in sgs.qlist(self.player:getPile("rainbow")) do
			if c:getSuit() == sgs.Sanguosha:getCard(id):getSuit() then
				can = false
				break
			end
		end
		if can then
			table.insert( validCards, c)
		end
	end

	if #validCards == 0 then return nil end
	self:sortByKeepValue(validCards)

	local huaxiangCards = {}
	local huaxiang = "slash|analeptic"
	local ban = table.concat(sgs.Sanguosha:getBanPackages(), "|")
	if not ban:match("maneuvering") then huaxiang = huaxiang .. "|analeptic|thunder_slash|fire_slash" end
	if not ban:match("wash_out") then huaxiang = huaxiang .. "|magic_analeptic|light_slash|iron_slash|power_slash" end
	if self.player:getMaxHp() <= 2 then
		huaxiang = huaxiang .. "|peach"
		if not ban:match("wash_out") then huaxiang = huaxiang .. "|super_peach" end
	end

	local huaxiangs = huaxiang:split("|")
	for i = 1, #huaxiangs do
		local forbidden = huaxiangs[i]
		local forbid = sgs.cloneCard(forbidden)
		if not self.player:isLocked(forbid) and self:canUseXihuaCard(forbid, true) then
			table.insert(huaxiangCards,forbid)
		end
	end

	self:sortByUseValue(huaxiangCards, false)
	for _,huaxiangCard in pairs (huaxiangCards) do
		local dummyuse = { isDummy = true }
		self:useBasicCard(huaxiangCard, dummyuse)
		if dummyuse.card then
			fakeCard = sgs.Card_Parse("@HuaxiangCard=" .. validCards[1]:getId() .. ":" .. huaxiangCard:objectName())
			return fakeCard
		end
	end
	return nil
end
sgs.ai_skill_use_func.HuaxiangCard=function(card,use,self)
	local userstring=card:toString()
	userstring=(userstring:split(":"))[3]
	local huaxiangcard=sgs.cloneCard(userstring)
	huaxiangcard:setSkillName("huaxiang")
	self:useBasicCard(huaxiangcard, use)
	if not use.card then return end
	use.card=card
end

function sgs.ai_cardsview_valuable.huaxiang(self, class_name, player)
	if (sgs.Sanguosha:getCurrentCardUseReason() == sgs.CardUseStruct_CARD_USE_REASON_UNKNOWN) then
		return nil
	end
	if self.player:getPile("rainbow"):length() > 3 then
		return nil
	end

	local cards = self.player:getCards("hs")
	--cards=self:touhouAppendExpandPileToList(self.player,cards)
	local validCards = {}
	for _,c in sgs.qlist(cards) do
		local can = true
		for _,id in sgs.qlist(self.player:getPile("rainbow")) do
			if c:getSuit() == sgs.Sanguosha:getCard(id):getSuit() then
				can = false
				break
			end
		end
		if can then
			table.insert( validCards, c)
		end
	end

	if #validCards == 0 then return nil end
	self:sortByKeepValue(validCards)

	local classname2objectname = {
		["Slash"] = "slash",  ["Analeptic"] = "analeptic", ["MagicAnaleptic"] = "magic_analeptic",
		["FireSlash"] = "fire_slash", ["ThunderSlash"] = "thunder_slash"
		, ["LightSlash"] = "light_slash", ["PowerSlash"] = "power_slash", ["IronSlash"] = "iron_slash"
	}
	if self.player:getMaxHp() <= 3 then
		classname2objectname["Jink"] = "jink"
		classname2objectname["ChainJink"] = "chain_jink"
		classname2objectname["LightJink"] = "light_jink"
	end
	if self.player:getMaxHp() <= 2 then
		classname2objectname["Peach"] = "peach"
		classname2objectname["SuperPeach"] = "super_peach"
	end
	if self.player:getMaxHp() <= 1 then
		classname2objectname["Nullification"] = "nullification"
	end
	if classname2objectname[class_name] then
		local viewcard = sgs.cloneCard(classname2objectname[class_name])
		if self.player:isLocked(viewcard) then
			return nil
		end
		return "@HuaxiangCard=" .. validCards[1]:getEffectiveId() .. ":" .. classname2objectname[class_name]
	end
end

--[彩雨]
sgs.ai_skill_invoke.caiyu = function(self,data)
	local prompt = data:toString()
	if prompt:match("discard") then
		return true
	elseif prompt:match("loseMaxHp") then
		return self.player:getMaxHp() > 1
	end
	return false
end

function caiyuValue(self, card)
	local hands = self.player:getCards("hs")
	local num = 0
	for _,c in sgs.qlist(hands) do
		if c:getSuit() == card:getSuit() then
			num = num + 1
		end
	end
	local value = 1/num
	return self:getKeepValue(card)* value
end
sgs.ai_skill_discard.caiyu = function(self,discard_num)
	local hands = self.player:getCards("hs")
	local card_table={}
	for _,c in sgs.qlist(hands) do
		local array={card = c, value= caiyuValue(self, c)}
		table.insert(card_table,array)
	end
	local compare_func = function(a, b)
		return a.value > b.value
	end
	table.sort(card_table, compare_func)

	local to_discard = {}
	for var=1, discard_num ,1 do
		table.insert(to_discard, card_table[var].card:getId())
	end
	return to_discard
end

--[绚烂]
sgs.ai_skill_invoke.xuanlan = true

--神 八意永琳
--[千年]
sgs.ai_skill_invoke.qiannian =  true

--神 八坂神奈子
--[侵略]
sgs.ai_choicemade_filter.cardResponded["@qinlue-discard"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		local current=self.room:getCurrent()
		sgs.updateIntention(player, current, 80)
	end
end


--[侵略] 只对敌人发动（对队友不发动；对队友的价值不如对敌人）
-- 说明: Qinlue::cost 走 room->askForCard("Slash,Weapon", "@qinlue-discard:<current>", ...)
--      current 为即将进入出牌阶段的角色；不是敌人（含队友）就返回 "." 不发动
sgs.ai_skill_cardask["@qinlue-discard"] = function(self, data)
	local current = data:toPlayer()

	if not current or not self:isEnemy(current) then return "." end
	local cards={}

	for _,c in sgs.qlist(self.player:getCards("hes")) do
		if c:isKindOf("Slash") or c:isKindOf("Weapon") then
			if self.player:canDiscard(self.player,c:getId()) then
				table.insert(cards,c)
			end
		end
	end
	if #cards==0 then return "." end
	self:sortByKeepValue(cards)
	return "$" .. cards[1]:getId()
end

sgs.ai_cardneed.qinlue = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  card:isKindOf("Slash") or card:isKindOf("EquipCard")
	end
end
sgs.qinlue_keep_value = {
	Slash           = 7.4,
	EquipCard = 6.5
}

--神 圣白莲
--[超人]这AI是错的
local chaoren_skill = {}
chaoren_skill.name = "chaoren"
table.insert(sgs.ai_skills, chaoren_skill)
chaoren_skill.getTurnUseCard = function(self, inclusive)
		local drawpile = self.room:getDrawPile()
		if drawpile:isEmpty() then return false end
		local acard = sgs.Sanguosha:getCard(drawpile:first())
		if not acard:isAvailable(self.player) then return false end
		local suit =acard:getSuitString()
		local number = acard:getNumberString()
		local card_id = acard:getEffectiveId()
		local slash_str = (acard:objectName()..":chaoren[%s:%s]=%d"):format(suit, number, card_id)

		local slash = sgs.Card_Parse(slash_str)

		assert(slash)
		return slash

end

function sgs.ai_cardsview_valuable.chaoren(self, class_name, player)
	local acard = sgs.Sanguosha:getCard(self.room:getDrawPile():first())
	if not acard then return nil end
	local suit =acard:getSuitString()
	local number = acard:getNumberString()
	local card_id = acard:getEffectiveId()

	--if class_name == "Slash" and acard:isKindOf("Slash") then
	--	return (acard:objectName()..":chaoren[%s:%s]=%d"):format(suit, number, card_id)
	--end
	if acard:isKindOf(class_name) then
		return (acard:objectName()..":chaoren[%s:%s]=%d"):format(suit, number, card_id)
	end
end

--神 古明地恋
--[人格] renge is compulsory; it only asks for a player to receive "chaowo"
sgs.ai_skill_playerchosen.renge = function(self, targets)
	local best
	for _, p in ipairs(sgs.QList2Table(targets)) do
		if self:isFriend(p) then
			if p == self.player then
				if not best then best = p end
			elseif not best or best == self.player or p:getHandcardNum() < best:getHandcardNum() then
				best = p
			end
		end
	end
	return best
end
-- 人格选人: 给友方赋权"朝我"偏友好
sgs.ai_playerchosen_intention.renge = function(self, from, to)
	sgs.updateIntention(from, to, -20)
end
--[自我] turning off all own skills for a whole turn is almost always a loss,
-- unless we are in danger and losing skills this turn is less harmful than dying
sgs.ai_skill_invoke.ziwo = function(self, data)
	return self.player:getHp() <= 1 and self.player:getHandcardNum() <= 1
end
--[本我] use a hand card at finish phase; prefer the most useful legal card
local benwo_use = function(self, allow_slash)
	local cards = sgs.QList2Table(self.player:getHandcards())
	if #cards == 0 then return "." end
	self:sortByUseValue(cards)
	for _, card in ipairs(cards) do
		if card:isKindOf("Jink") or card:isKindOf("Nullification") then
			-- not usable here
		elseif card:getTypeId() == sgs.Card_TypeEquip then
			local dummy_use = { isDummy = true }
			self:useEquipCard(card, dummy_use)
			if dummy_use.card then return dummy_use.card:toString() end
		elseif card:getTypeId() == sgs.Card_TypeTrick then
			local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
			self:useTrickCard(card, dummy_use)
			if dummy_use.card then
				if dummy_use.to and not dummy_use.to:isEmpty() then
					local names = {}
					for _, p in sgs.qlist(dummy_use.to) do table.insert(names, p:objectName()) end
					return dummy_use.card:toString() .. "->" .. table.concat(names, "+")
				end
				return dummy_use.card:toString()
			end
		elseif card:getTypeId() == sgs.Card_TypeBasic then
			if (not card:isKindOf("Slash")) or allow_slash then
				local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
				self:useBasicCard(card, dummy_use)
				if dummy_use.card then
					if dummy_use.to and not dummy_use.to:isEmpty() then
						local names = {}
						for _, p in sgs.qlist(dummy_use.to) do table.insert(names, p:objectName()) end
						return dummy_use.card:toString() .. "->" .. table.concat(names, "+")
					end
					return dummy_use.card:toString()
				end
			end
		end
	end
	return "."
end
sgs.ai_skill_use["BasicCard+^Jink+^Slash,TrickCard+^Nullification,EquipCard|.|.|hand,benwo!"] = function(self, prompt, method)
	return benwo_use(self, false)
end
sgs.ai_skill_use["BasicCard+^Jink,TrickCard+^Nullification,EquipCard|.|.|hand,benwo!"] = function(self, prompt, method)
	return benwo_use(self, true)
end
--[超我] limited: swap to another general with the same name
-- Never use it while holding renge: leaving koishi_god loses renge and strips benwo/ziwo
-- from everyone. Otherwise swap only when a god version of our general is still available,
-- or when we are wounded and the swap is worth more than the risk (emergency survival).
local chaowo_god_form = function(self)
	local general = self.player:getGeneralName()
	if general:find("_god", 1, true) then return nil end
	local god = general:split("_")[1] .. "_god"
	if sgs.Sanguosha:getGeneral(god) == nil then return nil end
	for _, p in sgs.qlist(self.room:getAllPlayers(true)) do
		if p:getGeneralName() == god then return nil end
	end
	return god
end
local chaowo_skill = {}
chaowo_skill.name = "chaowo"
table.insert(sgs.ai_skills, chaowo_skill)
function chaowo_skill.getTurnUseCard(self)
	if self.player:getMark("@chaowo") == 0 then return nil end
	if self.player:hasSkill("renge") then return nil end
	local god = chaowo_god_form(self)
	if god then return sgs.Card_Parse("@ChaowoCard=.") end
	if self.player:isWounded() and self.player:getHp() <= 1 then
		return sgs.Card_Parse("@ChaowoCard=.")
	end
	return nil
end
sgs.ai_skill_use_func.ChaowoCard = function(card, use, self)
	use.card = card
end
sgs.ai_use_value.ChaowoCard = 5
sgs.ai_use_priority.ChaowoCard = 8
sgs.ai_skill_choice.chaowo = function(self, choices, data)
	local list = choices:split("+")
	for _, choice in ipairs(list) do
		if choice:find("_god", 1, true) then return choice end
	end
	return list[1]
end

--神 洩矢诹访子
--[作祟]
sgs.ai_skill_invoke.zuosui = function(self,data)
	local damage =self.player:getTag("zuosui_damage"):toDamage()
	local isSlash = true
	if not damage.card or not damage.card:isKindOf("Slash") then
		isSlash = false
	end
	local need_damage =  self:getDamagedEffects(damage.to, damage.from, isSlash)
	if self:isFriend(damage.to) then
		if need_damage and damage.damage <= 1 then
			return false
		end
		return true
	elseif self:isEnemy(damage.to) then
		if  damage.damage <= 1 then

			return need_damage
		else
			return false
		end
	end
	return false
end
sgs.ai_skill_choice.zuosui= function(self, choices, data)
	if choices:match("losehp") then
		local target = self.player:getTag("zuosui_damage"):toDamage().to
		local number = self.player:getTag("zuosui_number"):toInt()
		local discard_num = target:getCards("hes"):length() - number
		if self:isEnemy(target)then
			if discard_num >= 2*number then
				return "discard"
			end
		else
			if discard_num < 2 or number >= 2 then
				return "discard"
			end
		end

		return "losehp"
	else
		local suwako =self.player:getTag("zuosui_source"):toPlayer()
		local minus_discard_num = self.player:getCards("hes"):length() - 4
		if self:isFriend(suwako) then
			if minus_discard_num <=1 then
				return "4"
			else
				return "1"
			end
		else
			return "1"
		end
		return "1"
	end
end

--[沃饶]
sgs.ai_skill_invoke.worao = function(self,data)
	return true
end
sgs.ai_skill_discard.worao = function(self)
	local use =self.player:getTag("worao_use"):toCardUse()
	local target = use.from
	if not target then return true end

	local woraoGive = {}
	local toGive, allcards = {}, {}
	local keep
	for _, card in sgs.qlist(self.player:getHandcards()) do
		if not keep and (isCard("Jink", card, self.player) or isCard("Analeptic", card, self.player)) then
			keep = true
		else
			table.insert(toGive, card)
		end
		table.insert(allcards, card)
	end

	local cards = #toGive > 0 and toGive or allcards
	if self:isFriend(target) then
		self:sortByKeepValue(cards, true)
		local card, friend = self:getCardNeedPlayer(cards)
		if card and friend and target:objectName() == friend:objectName() then
			table.insert(woraoGive, card:getId())
			return  woraoGive
		end
	else
		self:sortByKeepValue(cards)
	end

	table.insert(woraoGive, cards[1]:getId())
	return woraoGive
end
--[神话]
sgs.ai_skill_invoke.shenhua_discardmark = true

--神 丰聪耳神子
--[弘佛]
sgs.ai_skill_invoke.hongfo = function(self,data)
	return true
end
sgs.ai_skill_playerchosen.hongfo = function(self, targets)
	for _,p in sgs.qlist(targets) do
		if self:isFriend(p) then
			return p
		end
	end
	return targets:first()
end
-- 弘佛选人: 给友方为偏友好, 否则偏中立
sgs.ai_playerchosen_intention.hongfo = function(self, from, to)
	sgs.updateIntention(from, to, self:isFriend(to) and -30 or 10)
end

--[君威]
sgs.ai_skill_invoke.junwei =  true
sgs.ai_skill_cardask["@junwei-discard"] = function(self, data)
	local target = self.player:getTag("junwei_target"):toPlayer()
	if self:isFriend(target)  then return "." end
	local cards = {}
	for _, card in sgs.qlist(self.player:getCards("hes")) do
		if card:isRed() then continue end
		table.insert(cards,card)
	end
	if #cards == 0 then return "." end
	self:sortByKeepValue(cards)
	return "$" .. cards[1]:getEffectiveId()
end

function sgs.ai_slash_prohibit.junwei(self, from, to)
	if self:isFriend(to, from) or from:getKingdom() == to:getKingdom() then return false end

	if from:objectName() == self.player:objectName() then
		local num =self:getSuitNum("black", true)
		return num < 2
	end
	if self.player:getHandcardNum() == 2 then
		local needkongcheng = self:needKongcheng()
		if needkongcheng then
			return  false
		end
	end
	return true
end

--[问道]
sgs.ai_skill_use["@@wendao"] = function(self, prompt)
	if #self.enemies== 0    then return "." end
	self:sort(self.enemies,"handcard")

	local kingdoms = {}
	local  targets={}
	for _,p in pairs (self.enemies) do
		if self.player:canDiscard(p, "hs") then
			if not table.contains(kingdoms,p:getKingdom()) then
				table.insert(targets,p:objectName())
				table.insert(kingdoms,p:getKingdom())
			end
		end
	end
	if #targets >=1 then
		return "@WendaoCard=.->" .. table.concat(targets, "+")
	end
	return "."
end

--神 蓬莱山辉夜
--[神宝]
local shenbao_skill = {}
shenbao_skill.name = "shenbao_attach"
table.insert(sgs.ai_skills, shenbao_skill)

shenbao_skill.getTurnUseCard = function(self, inclusive)
	local spear = function(self, inclusive)
		if not self.player:hasWeapon("Spear") then return nil end
		local weapon = self.player:getWeapon()
		if weapon and weapon:isKindOf("Spear") then return nil end
		return turnUse_spear(self, inclusive, "Spear")
	end

	local jadeSeal = function(self, inclusive)
		if not self.player:hasTreasure("JadeSeal") then return nil end
		local treasure = self.player:getWeapon()
		if treasure and treasure:isKindOf("JadeSeal") then return nil end
		if self.player:hasFlag("JadeSeal_used") then
			return nil
		end
		local c = sgs.cloneCard("known_both", sgs.Card_NoSuit, 0)
		c:setSkillName("JadeSeal")
		c:setCanRecast(false)
		return c
	end

	return jadeSeal(self, inclusive) or spear(self, inclusive)
end

function sgs.ai_cardsview.shenbao_attach(self, class_name, player)
	if not self.player:hasWeapon("Spear") then return nil end
	local weapon = self.player:getWeapon()
	if weapon and weapon:isKindOf("Spear") then return nil end
	if class_name == "Slash" then
		return cardsView_spear(self, player, "shenbao")--"Spear"
	end
end

sgs.ai_view_as.shenbao_attach = function(card, player, card_place)
	if not player:hasFlag("Pagoda_used") then
		local suit = card:getSuitString()
		local number = card:getNumberString()
		local card_id = card:getEffectiveId()
		if card_place == sgs.Player_PlaceHand then
			if card:isBlack() then
				return ("nullification:Pagoda[%s:%s]=%d"):format(suit, number, card_id)
			end
		end
	end
end

-- 难题
sgs.ai_skill_invoke.nanti = true
sgs.ai_skill_discard.nanti = function(self, n)
	if n >= 3 then return {} end
	local slash = sgs.Sanguosha:cloneCard("Slash", sgs.Card_NoSuit, 0)
	slash:setSkillName("_nanti")
	slash:deleteLater()
	local use = {isDummy = true, to = sgs.SPlayerList()}
	self:useCardSlash(slash, use)
	if use.card then
		if use.to:length() == 1 and n == 2 then
			-- 如果只能杀一个，且需要弃两张牌，就要看必要性了
			local t = use.to:first()
			if self:hasHeavySlashDamage(self.player, slash, t) or self:isWeak(t) then
				-- 先杀着
			else
				use.card = nil
			end
		end
	end

	if use.card then
		return sgs.ai_skill_discard.gamerule(self, n, n)
	end

	return {}
end
sgs.ai_skill_use["@@nanti"] = function(self)
	local slash = sgs.Sanguosha:cloneCard("Slash", sgs.Card_NoSuit, 0)
	slash:setSkillName("_nanti")
	slash:deleteLater()
	local use = {isDummy = true, to = sgs.SPlayerList()}
	self:useCardSlash(slash, use)
	if use.card then
		local cardUse = sgs.CardUseStruct()
		cardUse.card = use.card
		cardUse.to = use.to
		return cardUse:toString()
	end
end

--神 小野塚小町
--[引渡]
function SmartAI:executorRewardOrPunish(victim,damage)
	local komachi = self.room:findPlayerBySkillName("yindu")
	local killer = self:findRealKiller(victim,damage)
	local executor
	if komachi then
		if komachi:objectName() == victim:objectName() then
			return killer
		end
		if not killer then
			return komachi
		else
			if sgs.evaluatePlayerRole(victim) == "rebel" then
					if self:isFriend(killer,komachi) then
						return killer
					else
						return komachi
					end
			elseif  sgs.evaluatePlayerRole(victim) == "neutral" then
				return komachi
			elseif  sgs.evaluatePlayerRole(victim) == "renegade" then
				return komachi
			else
				if killer:isLord() then
					if self:isFriend(komachi,killer) then
						return komachi
					else
						if killer:getCards("hes"):length() + killer:getPile("wooden_ox"):length() > 3 then
							return killer
						else
							return komachi
						end
					end
				else
					return komachi
				end
			end
		end

	else
		return killer
	end
end
sgs.ai_skill_invoke.yindu = function(self,data)
	local death = self.player:getTag("yindu_death"):toDeath()
	local executor = self:executorRewardOrPunish(death.who,death.damage)
	if executor then
		if executor:objectName() == self.player:objectName() then
			return true
		else
			return not self:isFriend(executor)
		end
	else
		return true
	end
end

--[换命]
sgs.ai_skill_invoke.huanming = function(self,data)
	local target = data:toPlayer()
	if self:isEnemy(target) then
		local selfrecover = math.min(target:getHp(),self.player:getMaxHp()) - self.player:getHp()
		local enemylose = target:getHp() - math.min(self.player:getHp(),target:getMaxHp())
		local dif =  selfrecover + enemylose
		if self:isWeak() then
			return dif >=2
		else
			return dif > 2
		end
	end
	return false
end
sgs.ai_choicemade_filter.skillInvoke.huanming = function(self, player, args, data)
	local to = data:toPlayer()
	if  to  and args[#args] == "yes" then
		if player:getHp()> to:getHp() then
			sgs.updateIntention(player, to, -50)
		elseif player:getHp() < to:getHp() then
			sgs.updateIntention(player, to, 100)
		end
	end
end

-- 神 西行寺幽幽子
--没写对策ai

--神 古明地觉
--[心花]
sgs.ai_skill_invoke.kuixin =  true
local xinhua_skill = {}
xinhua_skill.name = "xinhua"
table.insert(sgs.ai_skills, xinhua_skill)
xinhua_skill.getTurnUseCard = function(self)
	local XinhuaCards = {}
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		for _, id in sgs.qlist(p:getShownHandcards()) do
			local card = sgs.Sanguosha:getCard(id)
			if not self.player:isLocked(card) then
				table.insert(XinhuaCards, card)
			end
		end
	end
	if #XinhuaCards == 0 then return end

	self:sortByUseValue(XinhuaCards, false)
	for _,c in pairs (XinhuaCards) do
		local dummyuse = { isDummy = true, to = sgs.SPlayerList()}
		if c:isKindOf("BasicCard") then
			self:useBasicCard(c, dummyuse)
		elseif c:isKindOf("TrickCard") then
			self:useTrickCard(c, dummyuse)
		elseif c:isKindOf("EquipCard") then
			self:useEquipCard(c, dummyuse)
		end
		if dummyuse.card then
			--防止重铸
			if dummyuse.card:isKindOf("IronChain") or dummyuse.card:isKindOf("KnownBoth") then
				if not dummyuse.to or dummyuse.to:isEmpty() then return nil end
			end
			return sgs.Card_Parse("@XinhuaCard="..c:getEffectiveId())
		end
	end
	return nil
end
sgs.ai_skill_use_func.XinhuaCard=function(card,use,self)
	local xinhua = sgs.Sanguosha:getCard(card:getSubcards():first())
	if xinhua:getTypeId() == sgs.Card_TypeBasic then
		self:useBasicCard(xinhua, use)
	elseif xinhua:getTypeId() == sgs.Card_TypeTrick then
			self:useTrickCard(xinhua, use)
	elseif xinhua:getTypeId() == sgs.Card_TypeEquip then
		self:useEquipCard(xinhua, use)
	end
	if not use.card then return end
	use.card=card
end

sgs.ai_use_priority.XinhuaCard = 10
function sgs.ai_cardsview_valuable.xinhua(self, class_name, player)
	if (sgs.Sanguosha:getCurrentCardUseReason() == sgs.CardUseStruct_CARD_USE_REASON_UNKNOWN) then
		return nil
	end

	local XinhuaCards = {}
	for _, p in sgs.qlist(self.room:getOtherPlayers(player)) do
		for _, id in sgs.qlist(p:getShownHandcards()) do
			local card = sgs.Sanguosha:getCard(id)
			if card:isKindOf(class_name) then
				if sgs.Sanguosha:getCurrentCardUseReason() == sgs.CardUseStruct_CARD_USE_REASON_RESPONSE then
					if not player:isCardLimited(card, sgs.Card_MethodResponse) then
						table.insert(XinhuaCards, card)
					end
				else
					if not player:isLocked(card) then
						table.insert(XinhuaCards, card)
					end
				end
			end
		end
	end
	if #XinhuaCards == 0 then return end
	return "@XinhuaCard=" .. XinhuaCards[1]:getEffectiveId() .. ":" .. XinhuaCards[1]:objectName()
end

--神 射命丸文
--[风靡]
sgs.ai_skill_invoke.fengmi = true

--神 霍青娥
--[通灵]
local badSkills={"jiyi","chunmian","shiqu","zhenli","qiusuo","mengyan","huanwei","guaiqi","xiaoyin","fenghua",
"chunyi","jingjie","sisheng","jingdong","shouhuo","menfei","houhu","chunteng",
"zhouye","hongwu","shenqiang","yewang","jinguo","rengui","gaoao","caiyu","shenhua"}
local key_skills={"feixiang","mingyun","yongheng","qiuwen","xiangqi","jiushu","hpymsiyu","hezhou","shihui","xiezou","renou","yujian",
"qiji","fengshen","xinshang","fengrang"}
sgs.ai_skill_choice.tongling = function(self, choices)
	local choice_table = choices:split("+")
	table.removeOne(choice_table, "cancel")
	for index, achoice in ipairs(choice_table) do
		if table.contains(key_skills,achoice)  then return achoice end
	end
	for index, achoice in ipairs(choice_table) do
		if not table.contains(badSkills,achoice)  then return achoice end
	end
	return "cancel"
end

--[入魔]
function rumoNum(player)
	local loyalist, rebel, renegade = 0, 0 , 0
	for _,role in ipairs(player:getRoom():aliveRoles()) do
		if (role == "rebel") then
			rebel =rebel + 1
		elseif (role == "renegade") then
			renegade = renegade + 1
		elseif (role == "loyalist" or role == "lord") then
			loyalist = loyalist + 1
		end
	end
	renegade = math.min(renegade, 1)
	local num = math.max(renegade, loyalist);
	num = math.max(num, rebel)
	return num
end

local rumo_skill = {}
rumo_skill.name = "rumo"
table.insert(sgs.ai_skills, rumo_skill)
function rumo_skill.getTurnUseCard(self)
	if self.player:getMark("@rumo")==0 then return nil end
	local num = rumoNum(self.player)
	if num > 1 then
		return sgs.Card_Parse("@RumoCard=.")
	end
	return nil
end
sgs.ai_skill_use_func.RumoCard=function(card,use,self)
	local num =  rumoNum(self.player)
	local targets={}
	table.insert(targets, self.player)
	for _,p in ipairs (self.enemies) do
		if not p:isChained() and #targets < num then
			table.insert(targets, p)
		end
	end

	if #targets > 1 then
		use.card = card
		if use.to then
			for _,t in ipairs(targets) do
				use.to:append(t)
			end
			if use.to:length() >= 1 then return end
		end
	end
end

--神 封兽鵺
--暗云/本尊的 AI 见文件末尾追加段（暗云/本尊）。

-- 神 雾雨魔理沙
--[充能]
local chongneng_beneficial = function(card)
	return card:isKindOf("Peach") or card:isKindOf("GodSalvation") or card:isKindOf("AmazingGrace") or card:isKindOf("ExNihilo")
		or card:isKindOf("BoneHealing") or card:isKindOf("AllianceFeast") or card:isKindOf("SpringBreath")
end
local chongneng_harmful = function(self, card)
	if chongneng_beneficial(card) then return false end
	return self:touhouIsDamageCard(card) or card:isKindOf("Dismantlement") or card:isKindOf("Snatch")
end
local chongneng_can_add = function(self, card)
	return self.player:getMark("@star") > 0 and card:getTypeId() ~= sgs.Card_TypeEquip and not card:isKindOf("DelayedTrick")
		and not card:isKindOf("IronChain") and not card:isKindOf("LureTiger")
end
local chongneng_state = {}
local chongneng_find_target = function(self, use, friend)
	for _, p in sgs.qlist(use.to) do
		if friend then
			if self:isFriend(p) then return p end
		else
			if self:isEnemy(p) then return p end
		end
	end
	return nil
end
sgs.ai_skill_invoke.chongneng = function(self, data)
	chongneng_state = {}
	local use = data:toCardUse()
	if not use or not use.card or not use.to or use.to:isEmpty() then return false end
	local card = use.card
	local harmful = chongneng_harmful(self, card)
	if harmful and chongneng_find_target(self, use, true) then
		-- cancel the effect on a friend and gain a star
		chongneng_state.mode = "cancel"
		return true
	end
	if chongneng_can_add(self, card) then
		if harmful and chongneng_find_target(self, use, false) then
			-- spend a star to boost the effect on enemies
			chongneng_state.mode = "boost"
			return true
		end
		if not harmful and chongneng_beneficial(card) then
			chongneng_state.mode = "boost"
			return true
		end
	end
	-- no star yet but a spade hand card: cancel one target to gain a star and draw a card
	if self.player:getMark("@star") == 0 and card:getSuit() == sgs.Card_Spade then
		chongneng_state.mode = "cancel"
		return true
	end
	return false
end
sgs.ai_skill_playerchosen.chongneng = function(self, targets)
	local mode = chongneng_state.mode
	chongneng_state = {}
	local target_list = sgs.QList2Table(targets)
	if mode == "boost" then return nil end
	if mode == "cancel" then
		local friend_target
		for _, p in ipairs(target_list) do
			if self:isFriend(p) and (not friend_target or p:getHp() < friend_target:getHp()) then
				friend_target = p
			end
		end
		if friend_target then return friend_target end
		if #target_list > 0 then return target_list[1] end
		return nil
	end
	if #target_list == 0 then return nil end
	for _, p in ipairs(target_list) do
		if self:isEnemy(p) then return p end
	end
	return target_list[1]
end
-- 充能选人: 取消目标时选友方(偏友好), 否则选敌人(偏敌意)
sgs.ai_playerchosen_intention.chongneng = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_skill_choice.chongneng = function(self, choices, data)
	local opts = choices:split("+")
	for _, opt in ipairs(opts) do
		if opt:sub(-7) == "_second" then return opt end
	end
	for _, opt in ipairs(opts) do
		if opt:sub(-6) == "_first" then return opt end
	end
	return opts[1]
end
--[彗星] spend a star to repeat the card on the next player after the target
sgs.ai_skill_invoke.huixing = function(self, data)
	local parts = data:toString():split(":")
	if parts[1] ~= "target" then return false end
	local nextp = self.room:findPlayer(parts[3])
	if not nextp then return false end
	local card = sgs.cloneCard(parts[4], sgs.Card_NoSuit, 0)
	if not card then return false end
	local beneficial = card:isKindOf("Peach") or card:isKindOf("GodSalvation") or card:isKindOf("AmazingGrace") or card:isKindOf("ExNihilo")
	card:deleteLater()
	if beneficial then return self:isFriend(nextp) end
	return self:isEnemy(nextp)
end

--神 帕秋莉·诺蕾姬
--无

--神 爱丽丝·玛格特洛依德
--[文乐]
sgs.ai_skill_use["@@wenyue"] = function(self, prompt)
	local cards = {}
	for _,c  in sgs.qlist(self.player:getCards("hs")) do
		if not c:isKindOf("EquipCard") then
			table.insert(cards, c)
		end
	end
	if #cards == 0 then return "." end

	local tmp = self.player:getTag("wenyue_cards"):toIntList()
	--self.player:getPile("#wenyue_temp")
	local target
	local ids = {}
	for _,p in pairs(self.friends) do
		if not p:hasFlag("Global_wenyueFailed") then
			for _,id  in sgs.qlist(tmp) do
				local equip = sgs.Sanguosha:getCard(id):getRealCard():toEquipCard()
				if  not p:getEquip(equip:location()) then
					target = p
					table.insert(ids, id)
					break
				end
			end
		end
	end

	if not target then return "." end

	self:sortByUseValue(cards)
	table.insert(ids, cards[1]:getId())
	return "@WenyueCard=".. table.concat(ids, "+") .."->" .. target:objectName()
end

sgs.ai_skill_playerchosen.wenyue = function(self, targets)
	for _,p  in sgs.qlist(targets) do
		if self:isFriend(p) and not p:hasSkills("qianqiang|xianji") then
			return p
		end
	end
	return nil
end

sgs.ai_skill_choice.wenyue = function(self, choices, data)
	local target = self.player:getTag("wenyue_obtainer"):toPlayer()
	if self:isWeak(target) and choices:match("xianji") then
		return "xianji"
	end
	if choices:match("qianqiang") then
		return "qianqiang"
	end
	return choices:first()
end
sgs.ai_playerchosen_intention.wenyue = -20

--[千枪]
local qianqiang_skill = {}
qianqiang_skill.name = "qianqiang"
table.insert(sgs.ai_skills, qianqiang_skill)
qianqiang_skill.getTurnUseCard = function(self)
	if self.player:hasUsed("QianqiangCard") then return nil end
	if #self.enemies==0 then return nil end
	self:sort(self.enemies, "hp")

	local card
	for _,p in pairs(self.enemies) do
		for _,c  in sgs.qlist(self.player:getCards("hes")) do
		    if c:isKindOf("EquipCard") and not c:isKindOf("Armor") then
				local equip = c:getRealCard():toEquipCard()
				if  not p:getEquip(equip:location()) then
					card = c
					break
				end
			end
		end
	end
	if not card then return nil end
	return sgs.Card_Parse("@QianqiangCard="..card:getEffectiveId())
end
sgs.ai_skill_use_func.QianqiangCard = function(card, use, self)
	local target
	for _,p in pairs (self.enemies) do
		local card = sgs.Sanguosha:getCard(card:getEffectiveId())
		local equip = card:getRealCard():toEquipCard()
		if not p:getEquip(equip:location()) then
			target = p
			break
		end
	end

	if target then
		use.card = card
		if use.to then
			use.to:append(target)
			if use.to:length() >= 1 then return end
		end
	end
end

--[献祭]
--爱丽丝文乐捞回来的数量
local function xianji_num(self, alice, p)
	local self_num = 0
	for _,c  in sgs.qlist(self.player:getCards("hes")) do
		if c:isKindOf("EquipCard")then
			local equip = c:getRealCard():toEquipCard()
			if  not p:getEquip(equip:location()) then
				self_num = self_num + 1
				if self_num >= alice:getHandcardNum() then break end
			end
		end
	end
	return self_num
end
sgs.ai_skill_playerchosen.xianji = function(self, targets)
	local can_save = self:getAllPeachNum(self.player)+ self:getCardsNum("Analeptic")+self.player:getHp() >= 1
	if can_save then return nil end

	local alice = self.room:findPlayerBySkillName("wenyue")
	self:sort(self.enemies, "hp")
	for _,p  in pairs(self.enemies) do
		local target_num = p:getEquips():length()
		local self_num = 0
        if alice and not alice:isKongcheng()
			and alice:objectName() ~= self.player:objectName() and self:isFriend(alice) then
			self_num = xianji_num(self, alice, p)
		end
		local num = math.min(5, target_num + self_num)

		if num > 4 or target_num >=2 then return p end
	end

	self:sort(self.friends_noself, "hp")
	for _,p  in pairs(self.friends_noself) do
		local target_num = p:getEquips():length()
		if target_num > 0 then return p end
	end
	return nil
end
-- 献祭选人: 选敌人为偏敌意, 选友方为偏友好
sgs.ai_playerchosen_intention.xianji = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end

sgs.ai_skill_choice.xianji= function(self, choices, data)
	local target = self.player:getTag("xianji_target"):toPlayer()

	if self:isFriend(target) then
		return "recoverHP"
	end
	return "loseHP"
end

-- 神 风见幽香
--[朽叶]
local function getXiuye(self, player)
	player = player or self.player
	local hasBasic, hasTrick = false, false
	for _, id in sgs.qlist(player:getPile("xiuye")) do
		if sgs.Sanguosha:getCard(id):getTypeId() == sgs.Card_TypeBasic then
			hasBasic = true
		elseif sgs.Sanguosha:getCard(id):getTypeId() == sgs.Card_TypeTrick then
			hasTrick = true
		end
	end

	local cards = {}
	if hasBasic and hasTrick then return cards end
	local pile = self.room:getDiscardPile()
	if pile:isEmpty() then return cards end
	for _, id in sgs.qlist(pile) do
		local acard = sgs.Sanguosha:getCard(id)
		if (acard:getSuit() == sgs.Card_Club) and
			(((acard:getTypeId() == sgs.Card_TypeBasic) and (not hasBasic))
				or (acard:isNDTrick() and (not hasTrick))) then
			table.insert(cards, acard)
		end
	end
	return cards
end

local xiuye_skill = {}
xiuye_skill.name = "xiuye"
table.insert(sgs.ai_skills, xiuye_skill)
xiuye_skill.getTurnUseCard = function(self, inclusive)

		local cards = getXiuye(self)
		if #cards == 0 then return false end
		self:sortByUseValue(cards,true)
		local acard = cards[1]

		if not acard:isAvailable(self.player) then return false end
		local suit =acard:getSuitString()
		local number = acard:getNumberString()
		local card_id = acard:getEffectiveId()
		local slash_str = (acard:objectName()..":xiuye[%s:%s]=%d"):format(suit, number, card_id)

		local slash = sgs.Card_Parse(slash_str)
		--slash:setCanRecast(false) --不起作用
		assert(slash)
		return slash

end

function sgs.ai_cardsview_valuable.xiuye(self, class_name, player)
	if sgs.Sanguosha:getCurrentCardUseReason() == sgs.CardUseStruct_CARD_USE_REASON_RESPONSE then return nil end
	local cards = getXiuye(self, player)
	if #cards == 0 then return nil end
	local acard
	for _, c in ipairs(cards) do
		if c:isKindOf(class_name) then
			acard = c
			break
		end
	end
    --if whether the first player can choose demonstration of the patent world,
	if not acard then return nil end
	local suit =acard:getSuitString()
	local number = acard:getNumberString()
	local card_id = acard:getEffectiveId()

	return (acard:objectName()..":xiuye[%s:%s]=%d"):format(suit, number, card_id)

end

--[狂季]
sgs.ai_skill_invoke.kuangji =  true
sgs.ai_skill_choice.kuangji = function() return "putleaftoend" end

--神比那名居天子
--[天道]
sgs.ai_skill_invoke.tiandao = function(self,data)
	local target = data:toPlayer()
	local judge = self.player:getTag("tiandao"):toJudge()
	local need_reverse = false

	local function judgeIsGood(isGood,need_reverse)
		if need_reverse then
			return not isGood
		else
			return  isGood
		end
	end
	--静电 和 破坏 有逆转judgeisgood的时候  --暂时不管
	--使用牌的本身收益暂时不管，ai目前只为了改动判定的后续结果
	--

	if self:isEnemy(target) and judgeIsGood(judge:isGood(),need_reverse) then
		--local res = wunian_judge(self, judge.who, judge.card)
		return true
	end
	if self:isFriend(target) and not judgeIsGood(judge:isGood(),need_reverse) then
		--local res = wunian_judge(self, judge.who, judge.card)
		return true
	end
	return false
end

--神 封兽鵺
--[暗云] 游戏开始随机得 3 张“X”(化身)；相应时机可明置一张“X”并拥有其上技能；回合开始可明置一张静态/被动技能的“X”
-- 说明: AI 没有对话框，AnyunVS 在服务端直接问 ai_skill_choice.anyun（choices 是当前可用化身的
--       ViewAsSkill 名 + cancel），选定后写进 tag["anyun"]。这里优先挑能打用的技能，没有就 cancel。
sgs.ai_skill_choice.anyun = function(self, choices, data)
	-- 注意: 这个 choice 同时被 ensureAIChoice 与 #anyunShowStatic/#anyun_prohibit 共用，
	-- 但后两者用的是带 # 的 skill 名，不会落到这里。choices 只含 ViewAsSkill 名 + cancel。
	local list = choices:split("+")
	for _, c in ipairs(list) do
		if c ~= "cancel" then return c end
	end
	return "cancel"
end
--[暗云 ViewAs] AI 视角把 anyun 这个 ViewAsSkill 代理到隐藏武将的 ViewAsSkill：
--   玩家有的是 anyun（不是化身技能），所以 sgs.ai_view_as["anyun"] 必须返回化身技能的牌串
--   （skillName 用化身技能名，出牌时 room->showHiddenSkill(skillName) 会自动明置）。
local function anyun_hidden_skills(player)
	local list = {}
	for _, name in sgs.list(player:getHiddenGenerals()) do
		local g = sgs.Sanguosha:getGeneral(name)
		if g then
			for _, sk in sgs.qlist(g:getSkillList()) do
				list[#list + 1] = sk:objectName()
			end
		end
	end
	return list
end
sgs.ai_view_as.anyun = function(card, player, card_place, class_name)
	if card_place == sgs.Player_PlaceSpecial or card:hasFlag("using") then return nil end
	for _, askill in ipairs(anyun_hidden_skills(player)) do
		local callback = sgs.ai_view_as[askill]
		if type(callback) == "function" then
			local ret = callback(card, player, card_place, class_name)
			if ret then return ret end
		end
	end
	return nil
end
sgs.ai_cardsview_valuable.anyun = function(self, class_name, player)
	for _, askill in ipairs(anyun_hidden_skills(player)) do
		local callback = sgs.ai_cardsview_valuable[askill]
		if type(callback) == "function" then
			local ret = callback(self, class_name, player)
			if ret then return ret end
		end
	end
	return nil
end
sgs.ai_cardsview.anyun = function(self, class_name, player)
	for _, askill in ipairs(anyun_hidden_skills(player)) do
		local callback = sgs.ai_cardsview[askill]
		if type(callback) == "function" then
			local ret = callback(self, class_name, player)
			if ret then return ret end
		end
	end
	return nil
end
--[本尊] 锁定技: 回合结束若有明置的“X”，移除之、换一张新“X”并重置体力上限
-- 被动、无人可问；无需 invoke 钩子

--神 帕秋莉
--[贤石] 使用基本牌/普通锦囊时，可将本回合已指定过目标的不同名普通锦囊/基本牌的效果并入本牌，每回合限一次
-- 说明: XianshiDialog 是给人类点的；AI 玩家没有对话框，XianshiVS 会在服务端调用
--       ai_skill_choice.xianshi(choices) 决定并入哪张（cancel 表示不发动）。
sgs.ai_skill_choice.xianshi = function(self, choices, data)
	-- 优先伤害型(杀/决斗等)或拆顺这类有明确收益的牌；有杀就先选杀
	local list = choices:split("+")
	local pick = nil
	for _, c in ipairs(list) do
		if c == "cancel" then break end
		if c == "slash" or c == "duel" or c == "fire_attack" or c == "dismantlement" or c == "snatch" then
			pick = c
			break
		end
		if not pick then pick = c end
	end
	return pick or "cancel"
end
-- 奇妙五谷的 askForAG（reason xianshi）：取最有价值的一张
sgs.ai_skill_askforag.xianshi = function(self, card_ids)
	if #card_ids == 0 then return nil end
	local cards = {}
	for _, id in ipairs(card_ids) do
		local c = sgs.Sanguosha:getCard(id)
		if c then table.insert(cards, c) end
	end
	if #cards == 0 then return nil end
	self:sortByUseValue(cards, true)
	return cards[1]:getEffectiveId()
end
--[日月] 出牌阶段使用伤害型红牌/回复型黑牌可额外选择任意目标 —— 纯 TargetModSkill，无需 AI 钩子

--神 西行寺幽幽子
--[反魂] 进入濒死: 体力上限+1、回复至上限、摸 X 张 (X=体力上限)；结束阶段若体力上限>4 则死亡
--       无人可问（compulsory/eternal）——无需 invoke
--[诱死] 锁定技: 其他角色体力下限在你的回合内视为你的体力值 —— 静态，无需 AI

--ZUN
--[创幻] 游戏开始时随机观看 X 张游戏外武将并选择一张替换当前武将
--  说明：选将走 Room::askForGeneral，LuaAI 会回调 SmartAI:askForGeneral(generals)；
--       优先挑与自己同势力的候选，其次选综合强度高的（这里按天赋/属性权重粗估）。
-- (SmartAI:askForGeneral 在 smart-ai.lua 里，按同势力 > 体力上限 > 首个候选 的口径)


--神 魂魄妖梦（补）
--[半灵] 已有 banling_plus / banling_minus 选择
--[人鬼] rengui 已有

--神 八坂神奈子（补）
--[侵略] 已有 qinlue-discard / 效果 #qinlue_effect（强制）；补一个 @qinlue-discard1（被侵略方出闪/防具）
sgs.ai_skill_cardask["@qinlue-discard1"] = function(self, data)
	local source = data:toPlayer()
	if not source then return "." end
	-- 敌方侵略: 交最便宜的闪/防具避免被夺回合；友方侵略: 不交，让他拿额外回合
	if self:isFriend(source) then return "." end
	local cards = {}
	for _, c in sgs.qlist(self.player:getCards("hes")) do
		if (c:isKindOf("Jink") or c:isKindOf("Armor")) and self.player:canDiscard(self.player, c:getId()) then
			table.insert(cards, c)
		end
	end
	if #cards == 0 then return "." end
	self:sortByKeepValue(cards)
	return "$" .. cards[1]:getId()
end


--神 封兽鵺（补）
--[暗云 状态技] 回合开始时 choose 一张静态技能的“X”明置: 对应 reason = "#anyunShowStatic"
sgs.ai_skill_choice["#anyunShowStatic"] = function(self, choices, data)
	for _, c in ipairs(choices:split("+")) do
		if c ~= "cancel" then return c end
	end
	return "cancel"
end
--[暗云 非法目标] TargetConfirming 时 choose 一张 prohibit 技能的“X”明置: reason = "#anyun_prohibit"
sgs.ai_skill_choice["#anyun_prohibit"] = function(self, choices, data)
	for _, c in ipairs(choices:split("+")) do
		if c ~= "cancel" then return c end
	end
	return "cancel"
end


--神 比那名居天子（补）
--[地脉] 一名角色判定阶段开始时(无延时锦囊时执行对应牌的效果) / 每回合首次有角色伤害后 —— 永久技，强制触发，无 ask
-- 被动无需 AI hook

--神 小野冢小町
--[传武] 锁定技: 你与一名其他角色的距离至多为X(X=其体力值) —— Static，无需 AI
--[引渡] / [还命] 已有 ai_skill_invoke.yindu / huanming

--神 丰聪耳神子
--[改宗] 觉醒技（结束阶段、势力数<=2）: 强制发动 —— 无需 ai invoke；觉醒后失去弘佛、获得问道（@@wendao 已有 AI）
--[弘佛] 已有 ai_skill_invoke.hongfo

--神 霍青娥
--[还魂] 永久技: 其他角色死亡后若你已死亡且不属于现存最多势力，你以游戏开始时状态重新加入 —— 强制，无 ask
--[通灵] 已有 ai_skill_choice.tongling

--神 博丽灵梦
--[通界] 永久技: 其他角色明置身份若属于人数最多阵营你摸一张；其他角色不能于你回合内明置 —— 强制，无 ask

--神 蕾米莉亚（神 夜王）
--[夜王] 锁定技，已有 ai_damageInflicted.yewang
--[昼夜]/[红雾]/[神枪] 已有

--神 伊吹萃香
--[幻梦] 永久技: 游戏开始体力上限/体力=0，失去体力后摸3；回合开始手牌0则死；摸牌/弃牌阶段跳过 —— 强制，无 ask
--[萃香]/[虚影] 已有

--神 洩矢诹访子
--[神化] 锁定技: 结束阶段选择失去1点体力上限或弃所有信仰 —— 已有 ai_skill_invoke.shenhua_discardmark=true
-- 暗云/贤石 相关卡牌的意图(使用者对目标): 对敌人用为偏敌意, 对队友/自己用为偏友好
sgs.ai_card_intention.XianshiCard = function(self, card, from, tos)
	for _, to in ipairs(tos) do
		sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -10)
	end
end
